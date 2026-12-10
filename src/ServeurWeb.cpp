// Auteur de la contribution Web : a completer
#include "ServeurWeb.h"
#include <WiFi.h>
#include <LittleFS.h>

bool ServeurWeb::demarrer(FournisseurEtat fournisseur) {
    if (!fournisseur || !LittleFS.begin(false)) {
        Serial.println("Erreur LittleFS : televerser data avec Upload Filesystem Image.");
        return false;
    }
    etat = fournisseur;
    WiFi.mode(WIFI_AP);
    if (!WiFi.softAP("ATR-Feux", "ATR2026demo")) return false;
    serveur.on("/api/etat", HTTP_GET, [this]() {
        serveur.sendHeader("Cache-Control", "no-store");
        String json = etat();
        if (json.length() == 0) {
            serveur.send(503, "application/json", "{\"erreur\":\"Etat non disponible\"}");
            return;
        }
        serveur.send(200, "application/json", json);
    });
    serveur.on("/", HTTP_GET, [this]() {
        File fichier = LittleFS.open("/index.html", "r");
        if (!fichier) { serveur.send(503, "text/plain", "index.html absent"); return; }
        serveur.streamFile(fichier, "text/html; charset=utf-8");
        fichier.close();
    });
    serveur.serveStatic("/style.css", LittleFS, "/style.css");
    serveur.serveStatic("/script.js", LittleFS, "/script.js");
    serveur.begin();
    if (xTaskCreatePinnedToCore(tache, "Web", 8192, this, 1, &handleWeb, 0) != pdPASS) {
        serveur.stop(); WiFi.softAPdisconnect(true); return false;
    }
    Serial.print("Adresse du serveur : http://"); Serial.println(WiFi.softAPIP());
    return true;
}
void ServeurWeb::tache(void* parametre) {
    auto* self = static_cast<ServeurWeb*>(parametre);
    for (;;) {
        self->serveur.handleClient();
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
