[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/3GR8gYHV)
# Házi feladat

Név/Nevek NEPTUN kóddal:
- Lovászi Márton (IKQOC2)

# Feladat kiírás
Az én feladatom alapötlete egy fonalgrafikus algoritmus megvalósítása volt. A fonal grafikának a lényege az hogy egy keretbe szögeket ütnek majd ezeket a szögeket egy háttér előtt összekötik bizonyos sorrendben fonalakkal. A fonalak az alkotás során úgy vannak vezetve hogy reprezentáljanak egy mintát, alakot, vagy akár lemásoljanak jó közelítéssel egy képet. Az én programom egy felhasználó által választott képet valósít meg vonalak kirajzolásával. A felhasználó állítja be hogy milyen paraméterekkel fusson a program, lehetőség van állítani az összeköttetétsek számát, a fonal színeket, a kép nagyságát pixelekben (mivel az én megoldásomban minden pixel a kép szélén egy szöget reprezentál ezért ez jóval meg tudja növelni az algoritmus futásának idejét) és még sok mást értéket is. Ezeknek a paramétereknek az állításával lehetőség van nagyon pontos közelítést elérni a két kép közötti hasonlóságban. Maga a fő algoritmus igazából azokat az összeköttetéseket keresi amelyek behúzásával a legkevesebb lesz az eltérés az eredeti és a kreált kép között. Ennek a koncepciónak nem én vagyok a kitalálója, Petros Vrellis 2016-ban publikálta az első ilyen programot amely számítógépes algoritmus segítségével rajzol ki már meglévő képeket fonalból szögek között. Az én programom egy sajátos átdolgozása a koncepciónak mivel maga az algoritmus amivel ezeket megvalósítják csak részben publikus akár anyagi indoklásból is. Az algoritmus részletes működését leírtam a program kódjában kommentként a megfelelő helyen
A program az alábbi funkciókkal fog rendelkezni:

* A felhasználói felületet egy jól kialakított terminál alkalmazásban valósítom meg.
* Futtatási paraméterek állítása, mind az alkalmazásban, mind előre betölthető json konfigurációs fájlokban:
    - Az összeköttetések száma
    - A fekete és fehér vonalak aránya
    - A színek lerakásának sorrendje
    - A vonalak színének intenzitása
    - Automatikus mentés funkciók képre és szögsorrendre
    - A kész kép felbontásának állítása, ez változtatja a szögek mennyiségét is
* Rajzolás közbeni live kijelző a képről.
* Progress bar a rajzolás közben.
* A kreált kép mentése vektorgrafikus és jpg formátumban is.
* A szögek sorrendjének lementése, ha fizikálisan meg akarja csinálni valaki a képet.

# Megvalósított program
Az összes funkciót sikerült megvalósítani amiket feljebb felsoroltam. A kiíráshoz képest nincsenek eltérések.
Bekonfigurálni a programot több módon lehet.
- Be lehet konfigurálni egy JSON fájlon keresztül, a programban pedig ki lehet választani egy olyan opciót hogy a futási paramétereket A JSON fájlból olvassa ki. A repoban szereplő JSON fájl már be van konfigurálva az examples mappában található Chess.jpg kép megvalósítására.
- Be lehet a programot konfigurálni úgy is hogy a programban állítjuk be a paramétereket, van a főmenüben egy olyan opció hogy options, itt lehet beállítani az összes olyan paramétert amivel dolgozik a program.
Meg kell jegyezni, hogy elsőre kicsit lehet hogy bonyolult a konfigurálás, ha nem teljesen ismeri az ember a program működését. Ezért létrehoztam a főmenüben egy help opciót ami végigmegy az options menü összes paraméterén és segítséget nyújt a beállításhoz.

A programot fordítani a következő parancsal lehet: g++ main.cpp -o ThreadArt -std=c++17 -lpthread -lX11 -lm

A program 2 külön külső header only könyvtárat használ amelyek megtalálhatóak az includes mappában. Az egyik a CImg, ez a képek pixeleinek gray scale értékét segít feldolgozni valamint megjeleníteni a képeket. A másik pedig nlohman json kezelő könyvtára.

CImg: https://cimg.eu/

Json könyvtár: https://github.com/nlohmann/json



**Bemutató videó URL:**
https://drive.google.com/file/d/140gVwBcwe25RetDgpjLRmLyDgyadU96i/view?usp=sharing

# Tapasztalatok
A program megírása közben nagyon sok tapasztalatot gyűjtöttem a számítógépes grafikáról, rájöttem arra hogy amit alapnak vesz az ember pl egy sima vonalat két pont között a képernyőn azt valójában elég nehézkes megvalósítani, a vonalhoz például a Bresenham algoritmust használtam amely megmutatja egy pixelmátrixban hogy melyik pixelek alkotják a vonalat. Tapasztalatot gyűjtöttem még a párhuzamos programozásból a progress bar megvalósítása közben, ez a terület nekem teljesen új volt mivel még nem tanultam más tárgyból, ez volt az első találkozásom vele. Amit másképpen valósítanék meg, hogy elősször több kutatómunkát és tervezést csinálnék még mielőtt akár egy sor programot is írnék, sajnos ez a hiba nagyon sok újratervezést eredményezett, nyilván nem lehet mindent előre tudni és mindenre számítani de kevesebb lett volna a váratlanul felbukkanó probléma. Ilyen volt például a pixelek indexelésének megvalósítása mátrixos és koordinátarendszeres formában, ahol egy kép pixeleiről egy koordinátarendszer első kvadránsában gondolkodtam de mátrix elhelyezéssel kelett indexelnem (ezt részletezem a kódom kommentjében).

