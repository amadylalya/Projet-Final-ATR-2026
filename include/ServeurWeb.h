// Auteur de la contribution Web : a completer
#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

// Le fournisseur renvoie un instantane JSON. En mode reel, lire une copie
// protegee par mutex ou une file d'attente, sans modifier les sorties.
using FournisseurEtat = String (*)();
class ServeurWeb {
public:
    bool demarrer(FournisseurEtat fournisseur);
private:
    WebServer serveur{80};
    FournisseurEtat etat = nullptr;
    TaskHandle_t handleWeb = nullptr;
    static void tache(void* parametre);
};
