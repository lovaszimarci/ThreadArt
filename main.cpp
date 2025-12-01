#include "CImg.h"
#include "json.hpp"
#include <X11/X.h>
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <unistd.h>
#include <vector>
#include <math.h>
#include <bits/stdc++.h>
#include <utility>
#include <pthread.h>

int ROW_SIZE = 500;
int COL_SIZE = 500;
int STARTER_NAIL = 0;
float RATIO = 0.85; // the ratio of black line compared to the number of all lines
int NUMBER_OF_LINES =5000;
float BLACK_LINE_INTENSITY = 10.0f;
float WHITE_LINE_INTENSITY = 10.0f;
bool DEBUG = true;
std::string FILE_NAME =  "Chess.jpg";
std::string FIRST_COLOR = "b"; // b for black w for white
bool AUTO_SAVE = false;

//global variables for display
cimg_library::CImg<unsigned char>disp_img(COL_SIZE,ROW_SIZE,1,1,0);





//progres bar mutex
int progress = 0;
pthread_mutex_t progress_m = PTHREAD_MUTEX_INITIALIZER;

void UpdateProgress(int value){

    pthread_mutex_lock(&progress_m);
    progress = value;
    pthread_mutex_unlock(&progress_m);

}



struct PIXEL{

    float PIXEL_GrayScale;
    int index_x;
    int index_y;
    int coordinate_x;
    int coordinate_y;
    //position?

};

struct NAIL{
    int NailNumber;
    PIXEL p;

};



void Index_to_Coordinate(int &row, int& col, PIXEL &p){
    p.coordinate_x = col;
    p.coordinate_y = (ROW_SIZE-1) - row;

}


std::pair<float,char> Calculate_Error_Black(const std::vector<PIXEL>& original_line_P, const std::vector<PIXEL>& created_line_p) {

    // visszatérő érték a delta error (double), ahol negatív = jó (hiba csökkent)
    std::pair<float, char> delta_error_black;
    delta_error_black.first = 0.0;
    delta_error_black.second = 'b';

    //sotetitessel valo
    size_t n1 = std::min(original_line_P.size(), created_line_p.size());
    for (size_t i = 0; i < n1; ++i) {

        double o = original_line_P[i].PIXEL_GrayScale;
        double a = created_line_p[i].PIXEL_GrayScale;
        double a_new = a - BLACK_LINE_INTENSITY;

        if (a_new < 0.0){
            a_new = 0.0;
        }

        double old_err = (o - a) * (o - a);
        double new_err = (o - a_new) * (o - a_new);
        delta_error_black.first += (new_err - old_err);
    }

    return delta_error_black;
}

std::pair<float,char> Calculate_Error_White( std::vector<PIXEL>& original_line_P, const std::vector<PIXEL>& created_line_p) {

    // visszatérő érték a delta error (double), ahol negatív = jó (hiba csökkent)
    std::pair<float, char> delta_error_white;
    delta_error_white.first = 0.0;
    delta_error_white.second = 'w';


    // vilagositassal valo

    size_t n2 = std::min(original_line_P.size(), created_line_p.size());
    for (size_t i = 0; i < n2; ++i) {

        double o = original_line_P[i].PIXEL_GrayScale;
        double a = created_line_p[i].PIXEL_GrayScale;
        double a_new = a + WHITE_LINE_INTENSITY;

        if (a_new > 255.0){
            a_new = 255.0;
        }

        double old_err = (o - a) * (o - a);
        double new_err = (o - a_new) * (o - a_new);
        delta_error_white.first += (new_err - old_err);
    }


    return delta_error_white;
}


void SHOW(PIXEL**& Picture){


        cimg_library::CImg<unsigned char> gray_img(COL_SIZE, ROW_SIZE, 1, 1, 0);
        cimg_forXY(gray_img, x, y) {
            gray_img(x, y) = Picture[y][x].PIXEL_GrayScale;

        }

        //gray_img.save("blank.jpg");

        float zoom = 0.0;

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

            if(AUTO_SAVE == true){
                // 1080 x 1080 pixel save
                cimg_library::CImg<unsigned char> resized_default_save = gray_img.get_resize(ROW_SIZE,COL_SIZE);
                resized_default_save.save("output.jpg");
            }
        }
}



//matrix elrend

void Fill_Nails(std::vector<NAIL>& nails, PIXEL**& pixels){

    int nail_number = 1;

    // bal
    for(int i = ROW_SIZE-1;i>=0;i--){
        NAIL n;
        n.p = pixels[i][0];
        n.NailNumber = nail_number;
        nails[nail_number-1] = n;
        nail_number = nail_number + 1;
    }
    // felso
    for(int i = 1; i < ROW_SIZE; i ++){
        NAIL n;
        n.p = pixels[0][i];
        n.NailNumber = nail_number;
        nails[nail_number-1] = n;
        nail_number = nail_number + 1;

    }
    // jobb
    for(int i = 1; i < ROW_SIZE; i++){
        NAIL n;
        n.p = pixels[i][ROW_SIZE-1];
        n.NailNumber = nail_number;
        nails[nail_number-1] = n;
        nail_number = nail_number + 1;
    }
    //also
    for(int i = ROW_SIZE-1; i >= 1; i-- ){
        NAIL n;
        n.p = pixels[ROW_SIZE-1][i];
        n.NailNumber = nail_number;
        nails[nail_number-1] = n;
        nail_number = nail_number + 1;
    }
}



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

void Fill_Pixels(PIXEL**& OriginalPicture_P){

    //kep beolvasas
    cimg_library::CImg<unsigned char> img(FILE_NAME.c_str());

    // atmeretezes 200x200 pixelre
    img.resize(ROW_SIZE,COL_SIZE);

    int channels = img.spectrum();

    cimg_forXY(img, x, y) {
        //alapbol fekete feher kepekre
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
            // szines kepekre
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

        // g++ main.cpp -o gray -O2 -std=c++17 -lpthread -lX11 -lm

           // cimg_library::CImgDisplay disp(gray_img, "Gray Image");
           // while (!disp.is_closed()) disp.wait();

};

void Fill_Lines(NAIL &n1, NAIL &n2, std::vector<PIXEL>&created_line_P,std::vector<PIXEL>&original_line_P,
 PIXEL**& original_picture_P, PIXEL**& created_picture_P){
    //bresenham algorithm for calculating line between nails
    int current_x = n1.p.coordinate_x;
    int current_y = n1.p.coordinate_y;

    //calculating the differene of x y cordinates
    int dx = std::abs(n2.p.coordinate_x - n1.p.coordinate_x);
    int dy = std::abs(n2.p.coordinate_y - n1.p.coordinate_y);

    //calculating the direction of increment
    int sx = (n1.p.coordinate_x < n2.p.coordinate_x) ? 1:-1;
    int sy = (n1.p.coordinate_y < n2.p.coordinate_y) ? 1:-1;

    //calculating the error ---> this determines when to increment or decrement cordinates in a line
    int err = dx - dy;

    while(true){

        if (current_x < 0 || current_x >= COL_SIZE || current_y < 0 || current_y >= ROW_SIZE) {
            std::cerr << "Out of bounds in Fill_Lines: current_x=" << current_x
            << " current_y=" << current_y << std::endl;
            break; // vagy return; — így nem szór segfaultot, de jelezed a hibát
        }

        //inserting current pixel
        created_line_P.push_back(created_picture_P[(ROW_SIZE-1) - current_y][current_x]);
        original_line_P.push_back(original_picture_P[(ROW_SIZE-1) - current_y][current_x]);

        //checking if endpoint is reached
        if(current_x == n2.p.coordinate_x && current_y == n2.p.coordinate_y){
            break;
        }

        int e2 = 2*err; // (multiplying it with 2 to avoid fractions)

        //adjusting the error and coordinates
        if(e2> -dy){ // if the error has not grown too negative we can move to x
            err -= dy;
            current_x += sx;
        }

        if(e2 < dx){ // if the error has not grown too positive we can move y
            err += dx;
            current_y += sy;
        }
    }
}


void Draw_Black_Line_To_Picture(const std::vector<PIXEL>& line_P, PIXEL**& picture_P) {

    for(const PIXEL& px : line_P){
        float old_line = picture_P[px.index_x][px.index_y].PIXEL_GrayScale;
        float new_line = old_line - BLACK_LINE_INTENSITY;

        // clamp
        if(new_line < 0.0f) new_line = 0.0f;

        picture_P[px.index_x][px.index_y].PIXEL_GrayScale = new_line;
        //graybackground[px.index_x][px.index_y].PIXEL_GrayScale = new_line;
    }
}

void Draw_White_line_To_Picture(const std::vector<PIXEL>& line_P, PIXEL**& picture_P){
    for(const PIXEL& px : line_P){
        float old_line = picture_P[px.index_x][px.index_y].PIXEL_GrayScale;
        float new_line = old_line + WHITE_LINE_INTENSITY;

        // clamp
        if(new_line > 255.0f) new_line = 255.0f;

        picture_P[px.index_x][px.index_y].PIXEL_GrayScale = new_line;
        //graybackground[px.index_x][px.index_y].PIXEL_GrayScale = new_line;
    }
}



void Fill_graybackground(PIXEL**& CreatedPicture_P){

    for(int r = 0; r < ROW_SIZE; r++){
        for(int c = 0; c < COL_SIZE; c++){
            PIXEL p;
            p.PIXEL_GrayScale = 127;
            p.index_x = r;
            p.index_y = c;
            Index_to_Coordinate(r, c, p);
            CreatedPicture_P[r][c] = p;
        }
    }
}

void UpdateDisplay(PIXEL**& Picture_P, cimg_library::CImg<unsigned char>& disp_img, cimg_library::CImgDisplay& disp){
    cimg_forXY(disp_img, x, y){
        disp_img(x,y) = Picture_P[y][x].PIXEL_GrayScale;
    }
    disp.display(disp_img);
}



void CalculateBlackLines(
    NAIL &starter_P, NAIL &cur_nail_P, NAIL &prev_nail_P, std::vector<PIXEL>& Originalline_P,
    std::vector<NAIL>&Nails_P,std::vector<PIXEL>& CreatedLine_P, PIXEL**& OriginalPicture_P,
    PIXEL**& CreatedPicture_P, float &black_lines_P,cimg_library::CImgDisplay& display_P){


        std::vector<std::pair<float, char>> errors; // vector for the error values
        std::vector<int> nail_number_for_errors; // vector for the nail with the error
        std::pair<float,char> current_error;


        for(int i = 0; i < black_lines_P; i++){

                for(int j = 0; j < (ROW_SIZE*4)-3; j++){
                    if(cur_nail_P.p.coordinate_x != Nails_P[j].p.coordinate_x && cur_nail_P.p.coordinate_y != Nails_P[j].p.coordinate_y && Nails_P[j].NailNumber != prev_nail_P.NailNumber){ // checking if the nails are not on the same side of the rectangle
                        Fill_Lines(cur_nail_P, Nails_P[j], CreatedLine_P, Originalline_P, OriginalPicture_P, CreatedPicture_P); // calculating the error
                        current_error = Calculate_Error_Black(Originalline_P, CreatedLine_P);
                        errors.push_back(current_error); // adott vonal errorjanak tarolasa
                        nail_number_for_errors.push_back(j); // az adott erorrhoz tartozo szog sorszama
                        Originalline_P.clear();// empty the lines
                        CreatedLine_P.clear();


                    }
                }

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




                //drawing the line with smallest error to the picture
                Fill_Lines(cur_nail_P, Nails_P[nail_number_for_errors[index_of_smallest_error]], CreatedLine_P, Originalline_P, OriginalPicture_P, CreatedPicture_P);
                Draw_Black_Line_To_Picture(CreatedLine_P, CreatedPicture_P);
                UpdateDisplay(CreatedPicture_P, disp_img, display_P);
                cimg_library::cimg::wait(1);
                prev_nail_P = cur_nail_P; // az elozo pont
                cur_nail_P = Nails_P[nail_number_for_errors[index_of_smallest_error]]; //refressshing the current nail
                //std::cout<<cur_nail.NailNumber<<" "<<prev_nail.NailNumber<<"\n";
                Originalline_P.clear();// empty the lines
                CreatedLine_P.clear();
                errors.clear();// empty the errors and the number for errors
                nail_number_for_errors.clear(); // empty the nail numbers for errors
                int percent = (i*100) / NUMBER_OF_LINES;// updating mutex for progress bar
                UpdateProgress(percent);
            }

    }

void CalculateWhiteLines(
    NAIL &starter_P, NAIL &cur_nail_P, NAIL &prev_nail_P, std::vector<PIXEL>& Originalline_P,
    std::vector<NAIL>&Nails_P,std::vector<PIXEL>& CreatedLine_P, PIXEL**& OriginalPicture_P,
    PIXEL**& CreatedPicture_P, float &black_lines_P, cimg_library::CImgDisplay& display_P){


        std::vector<std::pair<float, char>> errors; // vector for the error values
        std::vector<int> nail_number_for_errors; // vector for the nail with the error
        std::pair<float,char> current_error;

        float white_lines = NUMBER_OF_LINES - black_lines_P;
        for(int i = 0; i < white_lines; i++){

                for(int j = 0; j < (ROW_SIZE*4)-3; j++){
                    if(cur_nail_P.p.coordinate_x != Nails_P[j].p.coordinate_x && cur_nail_P.p.coordinate_y != Nails_P[j].p.coordinate_y && Nails_P[j].NailNumber != prev_nail_P.NailNumber){ // checking if the nails are not on the same side of the rectangle
                        Fill_Lines(cur_nail_P, Nails_P[j], CreatedLine_P, Originalline_P, OriginalPicture_P, CreatedPicture_P); // calculating the error
                        current_error = Calculate_Error_White(Originalline_P, CreatedLine_P);
                        errors.push_back(current_error); // adott vonal errorjanak tarolasa
                        nail_number_for_errors.push_back(j); // az adott erorrhoz tartozo szog sorszama
                        Originalline_P.clear();// empty the lines
                        CreatedLine_P.clear();


                    }
                }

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




                //drawing the line with smallest error to the picture
                Fill_Lines(cur_nail_P, Nails_P[nail_number_for_errors[index_of_smallest_error]], CreatedLine_P, Originalline_P, OriginalPicture_P, CreatedPicture_P);
                Draw_White_line_To_Picture(CreatedLine_P, CreatedPicture_P);
                UpdateDisplay(CreatedPicture_P, disp_img, display_P);
                cimg_library::cimg::wait(1);
                prev_nail_P = cur_nail_P; // az elozo pont
                cur_nail_P = Nails_P[nail_number_for_errors[index_of_smallest_error]]; //refressshing the current nail
                //std::cout<<cur_nail.NailNumber<<" "<<prev_nail.NailNumber<<"\n";
                Originalline_P.clear();// empty the lines
                CreatedLine_P.clear();
                errors.clear();// empty the errors and the number for errors
                nail_number_for_errors.clear(); // empty the nail numbers for errors
                int percent = ((i+black_lines_P)*100) / NUMBER_OF_LINES; // update mutex for progress bar
                UpdateProgress(percent);

        }
    }

void UI_ClearTerminal(){
    std::cout << "\033[2J\033[H";
}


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
    AUTO_SAVE = j["auto save"];
    ROW_SIZE = j["pixels on one side"];
    COL_SIZE = j["pixels on one side"];

    file.close();
}

// fgv parameterk a kulon szalhoz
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
};


// thread wrapper function
void* Thread_Draw(void* arg){
    ThreadArgs* a = static_cast<ThreadArgs*>(arg);
    // call in order depending on FIRST_COLOR
    if(FIRST_COLOR == "b"){
        CalculateBlackLines(*a->starter, *a->cur_nail, *a->prev_nail,
                            *a->Originalline, *a->Nails, *a->CreatedLine,
                            a->OriginalPicture, a->CreatedPicture, *a->black_lines, *a->display);
        CalculateWhiteLines(*a->starter, *a->cur_nail, *a->prev_nail,
                            *a->Originalline, *a->Nails, *a->CreatedLine,
                            a->OriginalPicture, a->CreatedPicture, *a->black_lines, *a->display);
    } else {
        CalculateWhiteLines(*a->starter, *a->cur_nail, *a->prev_nail,
                            *a->Originalline, *a->Nails, *a->CreatedLine,
                            a->OriginalPicture, a->CreatedPicture, *a->black_lines, *a->display);
        CalculateBlackLines(*a->starter, *a->cur_nail, *a->prev_nail,
                            *a->Originalline, *a->Nails, *a->CreatedLine,
                            a->OriginalPicture, a->CreatedPicture, *a->black_lines, *a->display);
    }


    return nullptr;
}



int main(int argc, char *argv[]){


    int option1 = 0;
    while(option1 != 5){
        UI_ClearTerminal();
        std::cout<<"Choose an option:\n";
        std::cout<<"|1| Options\n";
        std::cout<<"|2| Load settings from config file\n";
        std::cout<<"|3| Start drawing\n";
        std::cout<<"|4| Help\n";
        std::cout<<"|5| Exit"<<std::endl;
        std::cin>>option1;
        switch(option1){
            //settings
            case 1: {
                int option2 = 0;
                while(option2 !=4){
                    UI_ClearTerminal();
                    std::cout<<"|1| Set the number of connections (recomended: 1-15000)\n";
                    std::cout<<"|2| Set the ratio of black and white lines\n";
                    std::cout<<"|3| Set the first color\n";
                    std::cout<<"|4| Set the number of pixels on each side(e.g 500)\n";
                    std::cout<<"|5| Set black line intensity\n";
                    std::cout<<"|6| Set white line intensity\n";
                    std::cout<<"|7| Set the name of source picture\n";
                    std::cout<<"|8| Autosave\n";
                    std::cout<<"|9| Return\n";
                    std::cin>>option2;

                    switch(option2){
                        case 1:
                            UI_ClearTerminal();
                            std::cout<<"Please set a value: ";
                            std::cin>>NUMBER_OF_LINES;
                            std::cout<<"Value is set, press enter to continue...";
                            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                            std::cin.get();
                            // todod confirm message
                            break;
                        case 2:
                            UI_ClearTerminal();
                            std::cout<<"Please set a ratio(e.g:0.7): ";
                            std::cin>>RATIO;
                            std::cout<<"Value is set, press enter to continue...";
                            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                            std::cin.get();
                            // todod confirm message
                            break;
                        case 3:{
                            UI_ClearTerminal();
                            std::cout<<"Please set the first color to be aplied('b' or 'w', black or white): ";
                            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                            int c = std::cin.get();
                            while(true){
                                if(c == 'b'){
                                    FIRST_COLOR = "b";
                                    std::cout<<"Value is set, press enter to continue...";
                                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                                    std::cin.get();
                                    break;
                                }
                                if(c == 'w'){
                                    FIRST_COLOR = "w";
                                    std::cout<<"Value is set, press enter to continue...";
                                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                                    std::cin.get();
                                    break;
                                }
                                else{
                                    std::cout<<"\nPlease enter a valid letter: ";
                                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                                    c = std::cin.get();
                                }
                            }
                            break;
                            }
                        case 4:
                            UI_ClearTerminal();
                            std::cout<<"Please set the pixel count(e.g:500): ";
                            std::cin>>ROW_SIZE;
                            COL_SIZE = ROW_SIZE;
                            std::cout<<"Value is set, press enter to continue...";
                            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                            std::cin.get();
                            break;
                        case 5:
                            UI_ClearTerminal();
                            std::cout<<"Please set the black line intensity(e.g 10.0): ";
                            std::cin>>BLACK_LINE_INTENSITY;
                            std::cout<<"Value is set, press enter to continue...";
                            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                            std::cin.get();
                            break;
                        case 6:
                            UI_ClearTerminal();
                            std::cout<<"Please set the white line intensity(e.g 10.0): ";
                            std::cin>>WHITE_LINE_INTENSITY;
                            std::cout<<"Value is set, press enter to continue...";
                            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                            std::cin.get();
                            break;
                        case 7:
                            UI_ClearTerminal();
                            std::cout<<"Please set the name of source picture: ";
                            std::cin>>FILE_NAME;
                            std::cout<<"Value is set, press enter to continue...";
                            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                            std::cin.get();
                            break;
                        case 8:{
                            UI_ClearTerminal();
                            std::string input;
                            std::cout<<"Please set the auto save option(e.g t/f): ";
                            std::cin>>input;
                            if(input == "t" || input == "true" || input == "True" || input == "T" || input == "TRUE"){
                                AUTO_SAVE = true;
                            }
                            else{
                                AUTO_SAVE = false;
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
                std::cout<<"Auto save: "<<AUTO_SAVE<<"\n";
                std::cout<<"Number of pixels on one side: "<<ROW_SIZE<<"\n";
                std::cout<< "Press enter to continue....";
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cin.get();

                //todo yaml parser beepites
                break;
            }
            case 3:{
                UI_ClearTerminal();


                std::cout<<"Drawing will start with the following parameter:\n";
                std::cout<<"\n";
                std::cout<<"Number of lines: "<<NUMBER_OF_LINES<<"\n";
                std::cout<<"Ratio of black to white lines: "<<RATIO<<"\n";
                std::cout<<"First color: "<<FIRST_COLOR<<"\n";
                std::cout<<"Black line intensity: "<<BLACK_LINE_INTENSITY<<"\n";
                std::cout<<"White Line intensity: "<<WHITE_LINE_INTENSITY<<"\n";
                std::cout<<"File name: "<<FILE_NAME<<"\n";
                std::cout<<"Auto save: "<<AUTO_SAVE<<"\n";
                std::cout<<"Number of pixels on one side: "<<ROW_SIZE<<"\n\n";
                std::cout<< "Press enter to start or q to quit ";
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                int c = std::cin.get();

                if(c == 'q'){
                    break;
                }


                cimg_library::CImgDisplay display(disp_img,"Live view");
                std::vector<PIXEL> Originalline;
                std::vector<PIXEL> CreatedLine;
                std::vector<NAIL> Nails(COL_SIZE*4);

                PIXEL** PixelList = new PIXEL*[ROW_SIZE];
                for(int i = 0; i < ROW_SIZE; i ++){
                    PixelList[i] = new PIXEL[COL_SIZE];
                }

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

                PIXEL** graybackground = new PIXEL*[ROW_SIZE];
                for(int i = 0; i < ROW_SIZE; i++){
                    graybackground[i] = new PIXEL[COL_SIZE];
                }


                Fill_graybackground(graybackground);
                // az eredeti kep megtoltese fekete feher ertekekkel
                Fill_Pixels(OriginalPicture); // megolti a matrixot az eredeti kep pixeleivel
                Fill_Created_Picutre(CreatedPicture); // megtolti feherrel a krealt kepet
                Fill_Nails(Nails, CreatedPicture); // szogek init ---> fill nails


                NAIL starter = Nails[STARTER_NAIL]; // starter nail init
                NAIL cur_nail = starter; // eppen aktualis nail (default a starter nail)
                NAIL prev_nail = cur_nail;




                //black lines 75% of the whole picture
                float black_lines = NUMBER_OF_LINES * RATIO;


                std::cout<<"\nDrawing in progress....\n";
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

                pthread_t draw_thread;
                if(pthread_create(&draw_thread, nullptr, Thread_Draw, &args) != 0){
                    std::cerr << "Failed to create draw thread\n";
                } else {
                // wait for it to finish (remove join if you want background execution)
                    int local_progress = 0;
                    while(true){
                        pthread_mutex_lock(&progress_m);
                        local_progress = progress;
                        pthread_mutex_unlock(&progress_m);

                        int barWidth = 50; // karakterekben
                        std::cout << "\r[";
                        int pos = barWidth * local_progress / 100;
                        for(int i = 0; i < barWidth; ++i){
                            if(i < pos) std::cout << "=";
                            else std::cout << " ";
                        }
                        std::cout << "] " << local_progress << "%" << std::flush;
                        if(progress >= 99){
                            break;
                        }
                        usleep(100);
                    }
                    pthread_join(draw_thread, nullptr);
                    //FREEE THE SLAVEEEES

                }
                SHOW(CreatedPicture);
                for(int i = 0 ; i < ROW_SIZE; i++){
                    delete[] PixelList[i];
                    delete[] OriginalPicture[i];
                    delete[] CreatedPicture[i];
                    delete[] graybackground[i];
                }
                delete[] PixelList;
                delete[] OriginalPicture;
                delete[] CreatedPicture;
                delete[] graybackground;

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
