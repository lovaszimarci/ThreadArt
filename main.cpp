#include "includes/CImg.h"
#include "includes/json.hpp"
#include <X11/X.h>
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <ios>
#include <iostream>
#include <limits>
#include <unistd.h>
#include <vector>
#include <math.h>
#include <bits/stdc++.h>
#include <utility>
#include <pthread.h>

//Compile: g++ main.cpp -o progname -std=c++17 -lpthread -lX11 -lm


//egyedi azonosito a fajl nevekhez
std::string TimeForFilename;


// ha a felhasznalo nem ad meg kezdo informaciokat akkor default parameterek beallitasa
int ROW_SIZE = 500;
int COL_SIZE = 500;
int STARTER_NAIL = 0;
float RATIO = 0.85;
int NUMBER_OF_LINES =5000;
float BLACK_LINE_INTENSITY = 10.0f;
float WHITE_LINE_INTENSITY = 10.0f;
std::string FILE_NAME =  "Chess.jpg";
std::string FIRST_COLOR = "b";
bool AUTO_SAVE_PICTURE = false;
bool AUTO_SAVE_NAIL_ORDER = false;


// ez a fugveny a kesobbiekben a mentett fajlok nevehez general ido stringet
std::string GenerateTimestampedFilenam() {

    auto t = std::time(nullptr); // aktualis ido lekerese
    auto tm = *std::localtime(&t); // aktualis ido helyi idore konvertalasa

    std::ostringstream oss;

    oss <<std::put_time(&tm, "%Y-%m-%d_%H-%M-%S"); // file name formazas
    return oss.str();
}


int steps = 0;
pthread_mutex_t steps_m = PTHREAD_MUTEX_INITIALIZER;
int progress = 0; // a kirajzolas kozbeni progress bar ertekenek alapja
pthread_mutex_t progress_m = PTHREAD_MUTEX_INITIALIZER;
// mivel a kirajzolas kulon thread ezert mutexel van kezelve a progress ertek frissitese es olvasasa

// progress bar ertek frissitesere szolgalo fuggveny, a rajzolo thread foja hasznalni
void UpdateProgress(){

    pthread_mutex_lock(&steps_m);
    steps= steps+1;
    pthread_mutex_unlock(&steps_m);

    pthread_mutex_lock(&progress_m);
    progress = (int)( ( (float)steps / NUMBER_OF_LINES ) * 100 );
    pthread_mutex_unlock(&progress_m);

}


// PIXEL strukt tarolja az informaciokat a kepekben minden pixelrol kulon-kulon
// index_x ---> a pixelnek az ot tarolo matrixban levo koordinataja (az indexelese a matrixnak)
// coordinate_x ---> mivel a kesobbiekben hasznalt vonal abrazolo algoritmus egy koordináta rendszerben gondolkodik
// ezert at kell valtani egy koordinata rendszer koordinatajara
// pl egy egy 10x10 pixeles kep matrix koordinataja [9][0] (ez a bal legalso pixel) akkor egy kordinata tengelyben ez (0,0)
struct PIXEL{

    float PIXEL_GrayScale; // gray scale ertek a pixel sotetsegenek meghatarozasara
    int index_x;
    int index_y;
    int coordinate_x;
    int coordinate_y;

};


// az osszekottetesre szolgalo elemek/szogek, a szog elnevezes a valosagban megvalositott mulakotasra utal ahol
// szogeket kotnek ossze
// gyakorlatilag a kep szelen szereplo pixelek valnak szogekke, annyi szog lesz ahany pixelesre van allitava a kep megjelenitese
struct NAIL{
    int NailNumber; // ez az adott szog egyedi azonositoja, a vegen a nail order meghatarozasanal ezek lesznek felhasznalva
    PIXEL p; // mivel minden szog egy pixel ezert lesz egy pixel erteke is

};


// matrix koordinata atvaltasa valodi origo kozeppontu koordinatara
void Index_to_Coordinate(int &row, int& col, PIXEL &p){
    p.coordinate_x = col;
    p.coordinate_y = (ROW_SIZE-1) - row;

}

void SaveToSVG(
    const std::vector<std::pair<char, int>>& nail_log, const std::vector<NAIL>& nails) {

    std::string full_filename = (GenerateTimestampedFilenam() + ".svg");
    std::ofstream svgFile(full_filename);

    if (!svgFile.is_open()) {
        std::cout << "Hiba: Nem sikerult megnyitni a fajlt irasra: " << full_filename << "\n";
        return;
    }

    // SVG fejlec
    svgFile << "<svg xmlns=\"http://www.w3.org/2000/svg\" "
            << "viewBox=\"0 0 " << COL_SIZE << " " << ROW_SIZE << "\" "
            << "width=\"" << COL_SIZE << "\" height=\"" << ROW_SIZE << "\">\n";

    // Feher hatter (fontos, hogy legyen mihez kepest fehernek lennie a vonalnak)
    svgFile << "<rect width=\"100%\" height=\"100%\" fill=\"white\"/>\n";

    // Opacitas kiszamitasa (3, 8 csak magic numberek amivel jobban meg a szinerosseg skalazas)
    double black_opacity = (double)(BLACK_LINE_INTENSITY * 3) / 255.0;
    double white_opacity = (double)(WHITE_LINE_INTENSITY * 6) / 255.0;

    // Vonalak csoportositasa
    svgFile << "<g stroke-width=\"0.5\" fill=\"none\">\n";

    int prev_nail_idx = STARTER_NAIL;

    for (const auto& step : nail_log) {
        int current_nail_idx = step.second;

            // koordinatak lekerdezese
            int x1 = nails[prev_nail_idx].p.index_y;
            int y1 = nails[prev_nail_idx].p.index_x;
            int x2 = nails[current_nail_idx].p.index_y;
            int y2 = nails[current_nail_idx].p.index_x;

            // Szinek es opacitas beallitasa a tipus alapjan
            std::string color = (step.first == 'b') ? "black" : "white";
            double current_opacity = (step.first == 'b') ? black_opacity : white_opacity;

            // Vonal kirajzolasa egyedi szinnel es opacitassal
            svgFile << "<line x1=\"" << x1 << "\" y1=\"" << y1 << "\" "
                    << "x2=\"" << x2 << "\" y2=\"" << y2 << "\" "
                    << "stroke=\"" << color << "\" "
                    << "stroke-opacity=\"" << current_opacity << "\" />\n";

        prev_nail_idx = current_nail_idx;
    }

    svgFile << "</g>\n";
    svgFile << "</svg>";

    svgFile.close();
    std::cout << "SVG mentve!\n";
}



// ez az algoritmus szamitja ki azt hogy melyik vonal behuzasaval ter el legkevesbe a krealt kep az eredeti keptol
// ez az ertek az error, minel kisebb annal jobb, a rendes behuzasoknal mindig a legkisebb hibaval rendelkezo vonalat huzza be az algoritmus
// ez a hibaszamitas a fekete vonalak behuzasara lett megkrealva, a testvere a feher vonalak hiba erteket keresi
std::pair<float,char> Calculate_Error_Black(const std::vector<PIXEL>& original_line_P, const std::vector<PIXEL>& created_line_p) {


    std::pair<float, char> delta_error_black; // itt tárolódik a hiba, float ertek: maga a hiba, char ertek: az adott vonal szine 'b'/'w'
    // init
    delta_error_black.first = 0.0;
    delta_error_black.second = 'b';

    // az aloritmus rovid mukodese:
    // o = az eredeti kep egy vonalaban szereplo pixel gray scale erteke
    // a = a krealt kep egy vonalaban szereplo pixel gray scale erteke (ez a legelejen egy feher negyzet, kesobb valtozik)
    // a_new = a krealt kep egy vonalaban szereplo pixelt sotetitettuk, igy kaptunk egy uj gray scale erteket, a sotetites erteket a user allitja be
    // old_err = az eredeti kep pixelenek gray scale erteketol vett elterese a sotetites elotti pixelnek az uj kepbol
    // new_err = ugyanez a sotetites utan ---> gray scale kisebb, pixel sotetebb
    // minden error negyzetes hogy felnagyitsa a nagyon nagy hibakat


    // az adott vonal minden pixelen szamolunk elterest igy a delta error minden pixel egyeni elteresenek osszege
    size_t n1 = std::min(original_line_P.size(), created_line_p.size());
    for (size_t i = 0; i < n1; ++i) {

        double o = original_line_P[i].PIXEL_GrayScale;
        double a = created_line_p[i].PIXEL_GrayScale;
        double a_new = a - BLACK_LINE_INTENSITY;

        // ha egy pixel elerte a nullat, vagyis teljesen fekete az algoritmus nem sotetiti tovabb
        if (a_new < 0.0){
            a_new = 0.0;
        }

        double old_err = (o - a) * (o - a);
        double new_err = (o - a_new) * (o - a_new);
        delta_error_black.first += (new_err - old_err);
    }

    return delta_error_black;
}


// a fent szereplo algoritmus implementacioja feher vonalakra
// itt hozza adunk a gray scale ertekhez, vagyis feheritjuk az adott pixelt
std::pair<float,char> Calculate_Error_White( std::vector<PIXEL>& original_line_P, const std::vector<PIXEL>& created_line_p) {

    std::pair<float, char> delta_error_white;
    delta_error_white.first = 0.0;
    delta_error_white.second = 'w';


    size_t n2 = std::min(original_line_P.size(), created_line_p.size());
    for (size_t i = 0; i < n2; ++i) {

        double o = original_line_P[i].PIXEL_GrayScale;
        double a = created_line_p[i].PIXEL_GrayScale;
        double a_new = a + WHITE_LINE_INTENSITY;

        // ha egy pixel elerte a 255, vagyis teljesen feher, akkor az algoritmus nem feheriti tovabb
        if (a_new > 255.0){
            a_new = 255.0;
        }

        double old_err = (o - a) * (o - a);
        double new_err = (o - a_new) * (o - a_new);
        delta_error_white.first += (new_err - old_err);
    }


    return delta_error_white;
}


// ez mutatja meg a CImg library segitsegevel a kesz kepet
void SHOW(PIXEL**& Picture){


        cimg_library::CImg<unsigned char> gray_img(COL_SIZE, ROW_SIZE, 1, 1, 0);
        cimg_forXY(gray_img, x, y) {
            // koordinatak meg vannak cserelve a mert a CImg nem matrix indexelessel tolti fel a kepet
            gray_img(x, y) = Picture[y][x].PIXEL_GrayScale;

        }

        // zoom funkcio erteke
        float zoom = 0.0;

        // kesz kep megjelenitese
        cimg_library::CImgDisplay disp(gray_img, "Gray Image");
        while (!disp.is_closed()){
            if(disp.is_resized()){
                disp.resize();


            if(disp.wheel()){
                int w = disp.wheel();
                zoom *= (w > 0) ? 1.1f : 0.9f;
                disp.set_wheel();
            }
            cimg_library::CImg<unsigned char> zoomed = gray_img.get_resize(gray_img.width()*zoom, gray_img.height()*zoom);
            disp.display(gray_img);
            disp.wait();

        }

            // auto save funkcio, ha be van kapcsolva automatikusan ment a kepet, ezt a user allitja be
            if(AUTO_SAVE_PICTURE == true){
                // 1080 x 1080 pixel save
                cimg_library::CImg<unsigned char> resized_default_save = gray_img.get_resize(ROW_SIZE,COL_SIZE);
                resized_default_save.save(("OutputPicture"+TimeForFilename+".jpg").c_str());
            }
        }
}




// A fugveny a kep szelen elhelyezkedo pixelek szogge alakitasaert felel
// a szogek koncepcioja a szog sctruct definialasanal van leirva
// a pixeleket mint szogeket egy NAIL vektorba teszi bele a program
void Fill_Nails(std::vector<NAIL>& nails, PIXEL**& pixels){

    // egyedi azonosito a szogekhez
    int nail_number = 1;

    // a kep ball szelen levo pixelek szogge alakitasa
    for(int i = ROW_SIZE-1;i>=0;i--){
        NAIL n;
        n.p = pixels[i][0];
        n.NailNumber = nail_number;
        nails[nail_number-1] = n;
        nail_number = nail_number + 1;
    }
    // a kep tetejen levo pixelek szogge alakitasa
    for(int i = 1; i < ROW_SIZE; i ++){
        NAIL n;
        n.p = pixels[0][i];
        n.NailNumber = nail_number;
        nails[nail_number-1] = n;
        nail_number = nail_number + 1;

    }
    // a kep jobb szelen levo pixelek szogge alakitasa
    for(int i = 1; i < ROW_SIZE; i++){
        NAIL n;
        n.p = pixels[i][ROW_SIZE-1];
        n.NailNumber = nail_number;
        nails[nail_number-1] = n;
        nail_number = nail_number + 1;
    }
    //a kep aljan levo pixelek szogge alakitasa
    for(int i = ROW_SIZE-1; i >= 1; i-- ){
        NAIL n;
        n.p = pixels[ROW_SIZE-1][i];
        n.NailNumber = nail_number;
        nails[nail_number-1] = n;
        nail_number = nail_number + 1;
    }
}


// ez a fugveny az init fazis soran feher pixelekkel tolti fel a kepet
// ez lesz a kiindulo allapot "feher vaszon"
void Fill_Created_Picutre(PIXEL**& CreatedPicture_P){

    for(int r = 0; r < ROW_SIZE; r++){
        for(int c = 0; c < COL_SIZE; c++){
            PIXEL p;
            p.PIXEL_GrayScale = 255;
            p.index_x = r;
            p.index_y = c;
            Index_to_Coordinate(r, c, p);
            CreatedPicture_P[r][c] = p;
        }
    }
}




// ez a fuggveny betolti a source kep pixeleit egy matrixba amivel a program a kesobbiekben dolgozik
void Fill_Pixels(PIXEL**& OriginalPicture_P){

    //kep beolvasas
    cimg_library::CImg<unsigned char> img(FILE_NAME.c_str());

    // kep atmeretezese a felhasznalo altal megadott meretre (kisebb pixel gyorsabban lefut, nagyobb szebb de tobb ido)
    img.resize(ROW_SIZE,COL_SIZE);

    // a source kep szincsatornai
    int channels = img.spectrum();

    cimg_forXY(img, x, y) {
        //alapbol fekete feher kepekre nem vegez gray scale ertek kikeverest
            unsigned char val;
            if(channels == 1){
                val = img(x,y,0,0);
                PIXEL p;
                p.PIXEL_GrayScale = val;
                p.index_x = y;
                p.index_y = x;
                Index_to_Coordinate(y, x, p);
                OriginalPicture_P[y][x] = p;

            }
            // szines kepekre gray scale erteket elo kell allitani, ehhez egy mar meglevo modszert alakalmaztam ami mar ismert es csak felhasznaltam
            else{

            unsigned char r = img(x, y, 0, 0);
            unsigned char g = img(x, y, 0, 1);
            unsigned char b = img(x, y, 0, 2);

            // RGB → Gray
            val = (unsigned char)(0.299 * r + 0.587 * g + 0.114 * b);

            PIXEL p;
            p.PIXEL_GrayScale = val;
            p.index_x = y;
            p.index_y = x;
            Index_to_Coordinate(y, x, p);
            OriginalPicture_P[y][x] = p;
            }
    }
};



// ez a fuggveny a Bresenham algoritmus segitsegevel kiszamitja hogy ket szog kozott mely pixelek vannek benne egy vonalban
// azert ezt az algoritmust hasznaltam mert nem hasznal float szamokat es nagyon gyors nagyobb matrixokon, valamint jol dokumentalt
// Bresenham mukodese vazlataiban:
//      Egy egyenes egyenlete leirja az idealis vonalat, ettol a vonaltol valo elterest egy error ertek fogja adni
//      ameddig az error nem lepi tul az error erteket a vonal nem valtozik, ha tullep az error egy erteket akkor pl feljebb lepunk egy pixelt
//
// ez az implementalas negativ meredeksegre is mukodik

void Fill_Lines(NAIL &n1, NAIL &n2, std::vector<PIXEL>&created_line_P,std::vector<PIXEL>&original_line_P,
 PIXEL**& original_picture_P, PIXEL**& created_picture_P){

    // jelenlegi x y ertekei a kezdo szognek, itt a koordinata ertekeit nezzuk a matrixnak
    int current_x = n1.p.coordinate_x;
    int current_y = n1.p.coordinate_y;

    // az elteres x és y tengely menten a kezdo es vegso szognek
    int dx = std::abs(n2.p.coordinate_x - n1.p.coordinate_x);
    int dy = std::abs(n2.p.coordinate_y - n1.p.coordinate_y);

    // ez a lejto iranyat hatarozza meg --> -1/1
    int sx = (n1.p.coordinate_x < n2.p.coordinate_x) ? 1:-1;
    int sy = (n1.p.coordinate_y < n2.p.coordinate_y) ? 1:-1;

    // az errror meghatarozasa, itt dol el hogy csusztatni kell-e egy adott iranyba a vonalt
    int err = dx - dy;



    while(true){

        // vonal invalid ertek ellenorzes
        if (current_x < 0 || current_x >= COL_SIZE || current_y < 0 || current_y >= ROW_SIZE) {
            std::cerr << "Out of bounds in Fill_Lines: current_x=" << current_x
            << " current_y=" << current_y << std::endl;
            break;
        }

        //az aktualis ertek beillesztese a vonalat megvalosito vectorba
        created_line_P.push_back(created_picture_P[(ROW_SIZE-1) - current_y][current_x]);
        original_line_P.push_back(original_picture_P[(ROW_SIZE-1) - current_y][current_x]);

        //elertuk-e a vegpontot
        if(current_x == n2.p.coordinate_x && current_y == n2.p.coordinate_y){
            break;
        }

        // 2-vel szorzas azert van benne hogy a tort ertekek el legyen kerulve
        int e2 = 2*err;

        //koordináták változtatása x es y menten
        if(e2> -dy){ //ha az error nem tul negativ akkor tudunk x iranyba haladni
            err -= dy;
            current_x += sx;
        }

        if(e2 < dx){ //ha az error nem tul pozitiv akkor tudunk y iranyba menni
            err += dx;
            current_y += sy;
        }
    }
}


// ez a fugveny valositja meg a gyakorlati rajzolast fekete vonallal --> sotetit
void Draw_Black_Line_To_Picture(const std::vector<PIXEL>& line_P, PIXEL**& picture_P) {


    for(const PIXEL& px : line_P){
        float old_line = picture_P[px.index_x][px.index_y].PIXEL_GrayScale;
        //sotetites a user altal megadott ertekkel
        float new_line = old_line - BLACK_LINE_INTENSITY;

        if(new_line < 0.0f) new_line = 0.0f;

        picture_P[px.index_x][px.index_y].PIXEL_GrayScale = new_line;
    }
}

// a fenti fugveny feher vonal rajzolo valtozata --> vilagosit
void Draw_White_line_To_Picture(const std::vector<PIXEL>& line_P, PIXEL**& picture_P){
    for(const PIXEL& px : line_P){
        float old_line = picture_P[px.index_x][px.index_y].PIXEL_GrayScale;
        // vilagositas a user altal megadott ertekkel
        float new_line = old_line + WHITE_LINE_INTENSITY;

        if(new_line > 255.0f) new_line = 255.0f;

        picture_P[px.index_x][px.index_y].PIXEL_GrayScale = new_line;
    }
}



// A live display frissitesere szolgalo fuggveny, minden vonal behuzasa utan meg van hivva

void UpdateDisplay(PIXEL**& Picture_P, cimg_library::CImg<unsigned char>& disp_img, cimg_library::CImgDisplay& disp){
    cimg_forXY(disp_img, x, y){
        disp_img(x,y) = Picture_P[y][x].PIXEL_GrayScale;
    }
    disp.display(disp_img);
}


// ez a fo algoritmusa a programnak, ez szamolja ki hogy melyik vonal legyen behuzva
// az lesz a kivalasztot vonal amelynek a legkisebb a hiba erteke (ezt reszleteztem a hibaszamolo algoritmus fugvenyenel)
// a fugveny vazlatos mukodese:
//      egy adot szogtol kezdve, minden szog kozott megnezi az adott vonalnak a hiba erteket, ezeket egy vectorban tarolja
//      amelyik szoghoz behuzva a vonalat a legkisebb a hiba ertek oda fogja behuzni a vonalat
//      ha a vonal be van huzva, a kovetkezo szog amelyhez megnezzuk a tobbi szog kozotti vonalat az elozo lepesben kivalasztott szog lesz
//      a fugvenynek van annyir memoriaja hogy az elozonek valasztott szoget nem tudja a kovetkezo lepesben valasztani
//      a fugvenyben a loop annyiszor fog lefutni amennyit beallitott a user
void CalculateBlackLines(
    NAIL &starter_P, NAIL &cur_nail_P, NAIL &prev_nail_P, std::vector<PIXEL>& Originalline_P,
    std::vector<NAIL>&Nails_P,std::vector<PIXEL>& CreatedLine_P, PIXEL**& OriginalPicture_P,
    PIXEL**& CreatedPicture_P, float &black_lines_P,cimg_library::CImgDisplay& display_P,
    std::vector<std::pair<char, int>>& NailNumberLog_P, cimg_library::CImg<unsigned char>&disp_img){


        std::vector<std::pair<float, char>> errors; // vektor a hiba ertekek tarolasara
        std::vector<int> nail_number_for_errors;  // az adott vonalhoz tartozo szognek az egyedi azonositojat tarolja(nail_number)
        std::pair<float,char> current_error; // az eppen adott hibat tarolo pair


        for(int i = 0; i < black_lines_P; i++){ // black lines a user altal van meghatarozva

                for(int j = 0; j < (ROW_SIZE*4)-3; j++){  //(ROW_SIZE*4)-3 a negyzet indexelese miatt van igy **magic number**
                    // megnezi hogy a ket szog nem ugyanazon az oldalan van e a negyzetben mert akkor nincs ertelme a vonalnak
                    if(cur_nail_P.p.coordinate_x != Nails_P[j].p.coordinate_x && cur_nail_P.p.coordinate_y != Nails_P[j].p.coordinate_y && Nails_P[j].NailNumber != prev_nail_P.NailNumber){
                        Fill_Lines(cur_nail_P, Nails_P[j], CreatedLine_P, Originalline_P, OriginalPicture_P, CreatedPicture_P); // ket szog kozotti vonal kalkulalasa es inicializalasa
                        current_error = Calculate_Error_Black(Originalline_P, CreatedLine_P); // hiba szamitasa az adott vonalra
                        errors.push_back(current_error); // jelenlegi error hozzaadasa a sok errorhoz
                        nail_number_for_errors.push_back(j); // az adott erorrhoz tartozo szog sorszamanak eltarolasa (egyedi azonosito)
                        // a vonalak kiuritese a kovetkezo vonalnak
                        Originalline_P.clear();
                        CreatedLine_P.clear();


                    }
                }

                // minimum kereso algoritmus
                std::pair<float,char> smallest_error;
                smallest_error.first = std::numeric_limits<double>::infinity();
                int index_of_smallest_error;
                //checking the smallest error line
                for(int k = 0; k < errors.size(); k++){
                    if(errors[k].first < smallest_error.first){
                        smallest_error.first = errors[k].first;
                        smallest_error.second = errors[k].second;
                        index_of_smallest_error = k;
                    }
                }




                //A legkisebb hibaval rendelkezo vonal vegleges kepre iratasa
                Fill_Lines(cur_nail_P, Nails_P[nail_number_for_errors[index_of_smallest_error]], CreatedLine_P, Originalline_P, OriginalPicture_P, CreatedPicture_P);
                Draw_Black_Line_To_Picture(CreatedLine_P, CreatedPicture_P);
                UpdateDisplay(CreatedPicture_P, disp_img, display_P);
                cimg_library::cimg::wait(1);

                // adding current nail to Log
                if(AUTO_SAVE_NAIL_ORDER == true || AUTO_SAVE_PICTURE == true){
                NailNumberLog_P.push_back({'b',cur_nail_P.NailNumber});
                }
                // program emlekezetenek frissitese
                prev_nail_P = cur_nail_P;
                cur_nail_P = Nails_P[nail_number_for_errors[index_of_smallest_error]];

                //ertekek visszaalitasa
                Originalline_P.clear();
                CreatedLine_P.clear();
                errors.clear();
                nail_number_for_errors.clear();

                // a progress bar ertekenek frissitese(mutex hasznalataval)
                UpdateProgress();
            }

    }

// az elozo fuggveny parja amely feher vonalakkal kot ossze szogeket, mukodesuk megegyezik

void CalculateWhiteLines(
    NAIL &starter_P, NAIL &cur_nail_P, NAIL &prev_nail_P, std::vector<PIXEL>& Originalline_P,
    std::vector<NAIL>&Nails_P,std::vector<PIXEL>& CreatedLine_P, PIXEL**& OriginalPicture_P,
    PIXEL**& CreatedPicture_P, float &black_lines_P, cimg_library::CImgDisplay& display_P,
    std::vector<std::pair<char, int>>& NailNumberLog_P, cimg_library::CImg<unsigned char>&disp_img){


        std::vector<std::pair<float, char>> errors;
        std::vector<int> nail_number_for_errors;
        std::pair<float,char> current_error;

        float white_lines = NUMBER_OF_LINES - black_lines_P;
        for(int i = 0; i < white_lines; i++){

                for(int j = 0; j < (ROW_SIZE*4)-3; j++){
                    if(cur_nail_P.p.coordinate_x != Nails_P[j].p.coordinate_x && cur_nail_P.p.coordinate_y != Nails_P[j].p.coordinate_y && Nails_P[j].NailNumber != prev_nail_P.NailNumber){
                        Fill_Lines(cur_nail_P, Nails_P[j], CreatedLine_P, Originalline_P, OriginalPicture_P, CreatedPicture_P);
                        current_error = Calculate_Error_White(Originalline_P, CreatedLine_P);
                        errors.push_back(current_error);
                        nail_number_for_errors.push_back(j);
                        Originalline_P.clear();
                        CreatedLine_P.clear();


                    }
                }

                std::pair<float,char> smallest_error;
                smallest_error.first = std::numeric_limits<double>::infinity();
                int index_of_smallest_error;
                for(int k = 0; k < errors.size(); k++){
                    if(errors[k].first < smallest_error.first){
                        smallest_error.first = errors[k].first;
                        smallest_error.second = errors[k].second;
                        index_of_smallest_error = k;
                    }
                }





                Fill_Lines(cur_nail_P, Nails_P[nail_number_for_errors[index_of_smallest_error]], CreatedLine_P, Originalline_P, OriginalPicture_P, CreatedPicture_P);
                Draw_White_line_To_Picture(CreatedLine_P, CreatedPicture_P);
                UpdateDisplay(CreatedPicture_P, disp_img, display_P);
                cimg_library::cimg::wait(1);

                //adding current nail to log
                if(AUTO_SAVE_NAIL_ORDER == true || AUTO_SAVE_PICTURE == true){
                NailNumberLog_P.push_back({'w', cur_nail_P.NailNumber});
                }

                prev_nail_P = cur_nail_P;
                cur_nail_P = Nails_P[nail_number_for_errors[index_of_smallest_error]];
                Originalline_P.clear();
                CreatedLine_P.clear();
                errors.clear();
                nail_number_for_errors.clear();

                UpdateProgress();

        }
    }


// Ez a template fuggveny univerzalisan minden adattipusra ellenőrzi a user inputjanak helyesseget
template <typename T>
void GetValidInput(T& variable, const std::string& prompt){
        while(true){
            std::cout<<prompt;
            if(std::cin>>variable){
                //sikerult a beolvasas
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                break;
            }
            else{
                std::cout<<"Error while reading input, please enter a valid value!\n";
                std::cin.clear();// hiba flag torlese az inputrol
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); // hibas input kidobasa
            }
        }
    }




// ez egy ui fugveny amely torli a terminalban az eddig leirt dolgokat
void UI_ClearTerminal(){
    std::cout << "\033[2J\033[H";
}

// config fajlt beolvaso fuggveny
// a config fajl json-nal van leirva, az olvasasat egy header only json feldolgozo libraryval van megoldva
// library link: https://github.com/nlohmann/json
void ReadJson(){
    std::ifstream file("config.json");
    nlohmann::json j;
    file>>j;

    NUMBER_OF_LINES = j["number of lines"];
    RATIO = j["ratio of black and white lines"];
    FIRST_COLOR = j["first color"];
    BLACK_LINE_INTENSITY = j["black line intensity"];
    WHITE_LINE_INTENSITY = j["white line intensity"];
    FILE_NAME = j["file name"];
    AUTO_SAVE_PICTURE = j["auto save picture"];
    AUTO_SAVE_NAIL_ORDER = j["auto save nail order"];
    ROW_SIZE = j["pixels on one side"];
    COL_SIZE = j["pixels on one side"];

    file.close();
}

// A CalculateBlackLines és CalculateWhiteLines fugvenyek kulon szalon vannak megvalositva a progress bar miatt
// ez a struct a fugveny prametereinek tarolasahoz van megcsinalva
struct ThreadArgs {
    NAIL* starter;
    NAIL* cur_nail;
    NAIL* prev_nail;
    std::vector<PIXEL>* Originalline;
    std::vector<PIXEL>* CreatedLine;
    std::vector<NAIL>* Nails;
    PIXEL** OriginalPicture;
    PIXEL** CreatedPicture;
    float* black_lines;
    cimg_library::CImgDisplay* display;
    std::vector<std::pair<char, int>>* NailNumberLog;
    cimg_library::CImg<unsigned char>*disp_img;
};


// wrapper fugveny a CalculateBlackLines es CalculateWhiteLines fugvenyekhez
void* Thread_Draw(void* arg){
    ThreadArgs* a = static_cast<ThreadArgs*>(arg);
    // call in order depending on FIRST_COLOR
    if(FIRST_COLOR == "b"){
        CalculateBlackLines(*a->starter, *a->cur_nail, *a->prev_nail,
                            *a->Originalline, *a->Nails, *a->CreatedLine,
                            a->OriginalPicture, a->CreatedPicture, *a->black_lines,
                            *a->display,*a->NailNumberLog, *a->disp_img);
        CalculateWhiteLines(*a->starter, *a->cur_nail, *a->prev_nail,
                            *a->Originalline, *a->Nails, *a->CreatedLine,
                            a->OriginalPicture, a->CreatedPicture, *a->black_lines,
                            *a->display,*a->NailNumberLog,*a->disp_img);
    } else {
        CalculateWhiteLines(*a->starter, *a->cur_nail, *a->prev_nail,
                            *a->Originalline, *a->Nails, *a->CreatedLine,
                            a->OriginalPicture, a->CreatedPicture, *a->black_lines,
                            *a->display,*a->NailNumberLog,*a->disp_img);
        CalculateBlackLines(*a->starter, *a->cur_nail, *a->prev_nail,
                            *a->Originalline, *a->Nails, *a->CreatedLine,
                            a->OriginalPicture, a->CreatedPicture, *a->black_lines,
                            *a->display,*a->NailNumberLog,*a->disp_img);
    }


    return nullptr;
}


void Log_NailNumbers(std::vector<std::pair<char, int>>& NailNumbers){
        std::ofstream file(("NailNumberLog"+TimeForFilename+".txt"));

        file<<"Nail numbers:\n";
        for(const auto&NailNumber: NailNumbers){
            file<<NailNumber.first<<" "<<NailNumber.second<<"\n";
        }

        file.close();
}






int main(int argc, char *argv[]){

    // A UI a terminalban van megvalositva, ehhez egy nagyobb switch caset hasznaltam

    int option1 = 0;
    while(option1 != 5){
        UI_ClearTerminal();
        std::cout<<"Choose an option:\n";
        std::cout<<"|1| Options\n";
        std::cout<<"|2| Load settings from config file\n";
        std::cout<<"|3| Start drawing\n";
        std::cout<<"|4| Help\n";
        std::cout<<"|5| Exit\n";

        std::cout << "Select: ";
        if (!(std::cin >> option1)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue; // ha rossz a bemenet ujrakezdjuk a fo ciklust
        }
        else{
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }


        switch(option1){
            //settings
            case 1: {
                int option2 = 0;
                while(option2 !=9){
                    UI_ClearTerminal();
                    std::cout<<"|0| Set the number of connections (recomended: 1-15000)\n";
                    std::cout<<"|1| Set the ratio of black and white lines\n";
                    std::cout<<"|2| Set the first color\n";
                    std::cout<<"|3| Set the number of pixels on each side(e.g 500)\n";
                    std::cout<<"|4| Set black line intensity\n";
                    std::cout<<"|5| Set white line intensity\n";
                    std::cout<<"|6| Set the name of source picture\n";
                    std::cout<<"|7| Autosave Created Picture\n";
                    std::cout<<"|8| Autosave Nail Order\n";
                    std::cout<<"|9| Return\n";

                    std::cout << "Select: ";
                    if (!(std::cin >> option2)) {
                        std::cin.clear();
                        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                        continue;
                    }


                    switch(option2){
                        case 0:

                            UI_ClearTerminal();
                            GetValidInput(NUMBER_OF_LINES, "Please set a value(int, recomended range: 1-15000): ");
                            std::cout<<"Value is set, press enter to continue...";
                            std::cin.get();
                            break;

                        case 1:

                            UI_ClearTerminal();
                            GetValidInput(RATIO,"Please set a ratio(e.g:0.7): " );
                            std::cout<<"Value is set, press enter to continue...";
                            std::cin.get();
                            break;

                        case 2:{
                            UI_ClearTerminal();
                            // Specifikus logika karakter ellenőrzésre
                            std::string colorInput;
                            while(true){
                                std::cout << "Please set the first color ('b' or 'w'): ";
                                std::cin >> colorInput;

                                if(colorInput == "b" || colorInput == "w"){
                                    FIRST_COLOR = colorInput;
                                    // Buffer takarítás
                                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                                    break;
                                } else {
                                    std::cout << "Invalid color! Please type 'b' for black or 'w' for white.\n";
                                    // ha rossz takaritjuk a buffert
                                    std::cin.clear();
                                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                                }
                            }
                            std::cout<<"Value is set, press enter to continue...";
                            std::cin.get();
                            break;

                        }
                        case 3:

                            UI_ClearTerminal();
                            GetValidInput(ROW_SIZE, "Please set the pixel count(e.g:500): ");
                            COL_SIZE = ROW_SIZE;
                            std::cout<<"Value is set, press enter to continue...";
                            std::cin.get();
                            break;

                        case 4:

                            UI_ClearTerminal();
                            GetValidInput(BLACK_LINE_INTENSITY, "Please set the black line intensity(e.g 10.0): ");
                            std::cout<<"Value is set, press enter to continue...";
                            std::cin.get();
                            break;

                        case 5:

                            UI_ClearTerminal();
                            GetValidInput(WHITE_LINE_INTENSITY, "Please set the white line intensity(e.g 10.0): ");
                            std::cout<<"Value is set, press enter to continue...";
                            std::cin.get();
                            break;

                        case 6:

                            UI_ClearTerminal();
                            GetValidInput(FILE_NAME, "Please set the name of source picture: ");
                            std::cout<<"Value is set, press enter to continue...";
                            std::cin.get();
                            break;

                        case 7:{
                            UI_ClearTerminal();
                            std::string input;
                            std::cout<<"Please set the picture auto save option(e.g t/f): ";
                            std::cin>>input;
                            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

                            if(input == "t" || input == "true" || input == "True" || input == "T" || input == "TRUE"){
                                AUTO_SAVE_PICTURE = true;
                            }
                            else{
                                AUTO_SAVE_PICTURE = false;
                            }
                            break;
                        }
                        case 8:{
                            UI_ClearTerminal();
                            std::string input;
                            std::cout<<"Please set the nail order auto save option(e.g t/f): ";
                            std::cin>>input;
                            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

                            if(input == "t" || input == "true" || input == "True" || input == "T" || input == "TRUE"){
                                AUTO_SAVE_NAIL_ORDER = true;
                            }
                            else{
                                AUTO_SAVE_NAIL_ORDER = false;
                            }
                            break;
                        }
                        case 9:
                            break;
                    }
                }
                break;
            }
            case 2: {
                UI_ClearTerminal();
                std::cout<<"Loading from JSON file....\n";
                std::cout<<"\n";
                ReadJson();
                std::cout<<"Loaded config:\n";
                std::cout<<"\n";
                std::cout<<"Number of lines: "<<NUMBER_OF_LINES<<"\n";
                std::cout<<"Ratio of black to white lines: "<<RATIO<<"\n";
                std::cout<<"First color: "<<FIRST_COLOR<<"\n";
                std::cout<<"Black line intensity: "<<BLACK_LINE_INTENSITY<<"\n";
                std::cout<<"White Line intensity: "<<WHITE_LINE_INTENSITY<<"\n";
                std::cout<<"File name: "<<FILE_NAME<<"\n";
                std::cout<<"Auto save picture: "<<AUTO_SAVE_PICTURE<<"\n";
                std::cout<<"Auto save nail order: "<< AUTO_SAVE_NAIL_ORDER<<"\n";
                std::cout<<"Number of pixels on one side: "<<ROW_SIZE<<"\n";
                std::cout<< "Press enter to continue....";
                std::cin.get();


                break;
            }
            case 3:{

                // itt valosul meg a rajzolo resze a programnak
                pthread_mutex_lock(&steps_m);
                steps = 0;
                pthread_mutex_unlock(&steps_m);

                pthread_mutex_lock(&progress_m);
                progress = 0;
                pthread_mutex_unlock(&progress_m);

                UI_ClearTerminal();
                std::cout<<"Drawing will start with the following parameter:\n";
                std::cout<<"\n";
                std::cout<<"Number of lines: "<<NUMBER_OF_LINES<<"\n";
                std::cout<<"Ratio of black to white lines: "<<RATIO<<"\n";
                std::cout<<"First color: "<<FIRST_COLOR<<"\n";
                std::cout<<"Black line intensity: "<<BLACK_LINE_INTENSITY<<"\n";
                std::cout<<"White Line intensity: "<<WHITE_LINE_INTENSITY<<"\n";
                std::cout<<"File name: "<<FILE_NAME<<"\n";
                std::cout<<"Auto save picture: "<<AUTO_SAVE_PICTURE<<"\n";
                std::cout<<"Auto save nail order: "<<AUTO_SAVE_NAIL_ORDER<<"\n";
                std::cout<<"Number of pixels on one side: "<<ROW_SIZE<<"\n\n";
                std::cout<< "Press enter to start or q to quit ";

                char c = std::cin.get();
                if(c == 'q'){
                    break;
                }


                //A CImg display-re egy globális valtozo, ez jeleniti meg a live, frissulo nezetet a kirajzolasnak.
                cimg_library::CImg<unsigned char>disp_img(COL_SIZE,ROW_SIZE,1,1,0);

                // CImg live displaynek a masik resze itt van deklaralva hogy csak akkor jelenjen meg amikor a rajzolas elindult
                cimg_library::CImgDisplay display(disp_img,"Live view");

                TimeForFilename = GenerateTimestampedFilenam();

                std::vector<PIXEL> Originalline; // az eredeti kepen szereplo vonal definialas
                std::vector<PIXEL> CreatedLine; // a krealt kepen szereplo vonal definialas
                std::vector<NAIL> Nails(COL_SIZE*4); // a szogeket tarolo vector definialas

                std::vector<std::pair<char, int>> NailNumberLog;


                //az eredeti kep pixelei matrixos formaban
                PIXEL** OriginalPicture = new PIXEL*[ROW_SIZE];
                for(int i = 0; i < ROW_SIZE; i++){
                    OriginalPicture[i] = new PIXEL[COL_SIZE];
                }

                // a vonallal kitoltott kep pixelei matrix formaban
                PIXEL** CreatedPicture = new PIXEL*[ROW_SIZE];
                for(int i = 0; i < ROW_SIZE; i++){
                    CreatedPicture[i] = new PIXEL[COL_SIZE];
                }


                Fill_Pixels(OriginalPicture); // megolti az eredeti kep matrixat az eredeti kep pixeleivel
                Fill_Created_Picutre(CreatedPicture); // megtolti feherrel a krealt kep matrixat
                Fill_Nails(Nails, CreatedPicture); // szogek meghatarozasa es eltarolasa


                NAIL starter = Nails[STARTER_NAIL]; // az algoritmus kezdo szogenek meghatarozasa
                NAIL cur_nail = starter; // eppen aktualis nail (default a starter nail)
                NAIL prev_nail = cur_nail;




                // a fekete vonalak mennyisegenek beallitasa, a fekete vonalak a teljes vonalak x szeresenek fekete, a tobbi feher
                float black_lines = NUMBER_OF_LINES * RATIO;


                std::cout<<"\nDrawing in progress....\n";

                // thread struct parametereinek inicializalasa a fuggveny parameterekkel
                ThreadArgs args;
                args.starter = &starter;
                args.cur_nail = &cur_nail;
                args.prev_nail = &prev_nail;
                args.Originalline = &Originalline;
                args.CreatedLine = &CreatedLine;
                args.Nails = &Nails;
                args.OriginalPicture = OriginalPicture;
                args.CreatedPicture = CreatedPicture;
                args.black_lines = &black_lines;
                args.display = &display;
                args.NailNumberLog = &NailNumberLog;
                args.disp_img = &disp_img;

                // thread letrehozasa
                pthread_t draw_thread;
                if(pthread_create(&draw_thread, nullptr, Thread_Draw, &args) != 0){
                    std::cerr << "Failed to create draw thread\n";
                } else {

                    // progress bar lokalis valtozoja
                    int local_progress = 0;
                    while(true){
                        // progress ertek mutexel valo olvasasa
                        pthread_mutex_lock(&progress_m);
                        local_progress = progress;
                        pthread_mutex_unlock(&progress_m);

                        // progress bar megvalositasa fancy modon
                        int barWidth = 50;
                        std::cout << "\r[";
                        int pos = barWidth * local_progress / 100;
                        for(int i = 0; i < barWidth; ++i){
                            if(i < pos) std::cout << "=";
                            else std::cout << " ";
                        }
                        std::cout << "] " << local_progress << "%" << std::flush;
                        if(progress >= 100){
                            break;
                        }
                        usleep(100000);
                    }

                    // szal megvarasa
                    pthread_join(draw_thread, nullptr);


                }
                //vegso kep abrazolasa
                SHOW(CreatedPicture);

                //FREEE THE SLAVEEEES
                for(int i = 0 ; i < ROW_SIZE; i++){
                    delete[] OriginalPicture[i];
                    delete[] CreatedPicture[i];
                }
                delete[] OriginalPicture;
                delete[] CreatedPicture;

                if(AUTO_SAVE_NAIL_ORDER == true){
                    Log_NailNumbers(NailNumberLog);

                }
                if(AUTO_SAVE_PICTURE == true){
                    SaveToSVG(NailNumberLog, Nails);
                }

                std::cout<<"\nDrawing finished, press enter to continue....";
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cin.get();
                break;

            }

            case 4:{
                UI_ClearTerminal();
                std::cout<<"HELP FOR FUNCTIONS:\n\n";
                std::cout<<"NUMBER OF CONNECTIONS: \nIt tels how many connections are there between the nails, e.g.: 10 connections equals to 10 lines (recomended: 6000)\nEvery picture needs different number of connections.\n\n";
                std::cout<<"RATIO OF WHITE LINES TO BLACK LINES:\nIt tells how much of the total lines is black or white\n";
                std::cout<<"The value is between 0 and 1. If you set it to 0.85, the 85% of the lines is black and 15% is white\n\n";
                std::cout<<"FIRST COLOR:\nIt tells the program what is the first color to be aplied.\n";
                std::cout<<"E.g.: If you choose 'w'(white), the program will lay down white lines first, when finished it continues with the black lines\n\n";
                std::cout<<"BLACK AND WHITE LINE INTENSITY:\nIt tels the program how dark is one line, or how bright in the case of white lines (recomended: 10.0)\n\n";
                std::cout<<"NUMBER OF PIXELS ON ONE SIDE:\nThe final image will be a square, so pixels on only one side is needed to be fixed\n\n";
                std::cout<< "Press enter to continue....";
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cin.get();
                break;
            }
            case 5:{

                break;
            }
        }
    }

    return 0;
}
