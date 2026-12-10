/*
 * Fichier : config.h
 * Auteur  : [TON NOM]
 * Role    : Constantes de duree et de configuration FreeRTOS.
 */
#pragma once
#include <stdint.h>

// ---------- Durees de la sequence (ms) ----------
constexpr uint32_t DUREE_TOUT_ROUGE_MS   = 1000;   // exige par l'enonce
constexpr uint32_t DUREE_GAUCHE_OE_MS    = 6000;   // virage a gauche protege Ouest/Est
constexpr uint32_t DUREE_VERT_OE_MS      = 15000;
constexpr uint32_t DUREE_VERT_NS_MS       = 12000;
constexpr uint32_t DUREE_JAUNE_MS        = 3000;
constexpr uint32_t PERIODE_CLIGNOTE_MS   = 250;    // clignotement vert pieton
constexpr uint32_t DELAI_REDUCTION_DEMANDE_MS = 1000;
constexpr uint32_t DUREE_MIN_MARCHE_PIETON_MS = 5000;  // un pieton qui marche garde au moins ce temps de vert
constexpr uint32_t PERIODE_SONDAGE_BOUTONS_MS = 10;

// ---------- FreeRTOS ----------
constexpr uint8_t  TAILLE_FILE_MESSAGES  = 10;
constexpr uint32_t PILE_TACHE_OCTETS     = 4096;
constexpr uint8_t  PRIORITE_INTERSECTION = 2;
constexpr uint8_t  PRIORITE_MONITEUR     = 1;
constexpr uint8_t  COEUR_INTERSECTION    = 1;
constexpr uint8_t  COEUR_MONITEUR        = 0;
// ---------- Securite ----------
constexpr uint32_t PERIODE_ROUGE_CLIGNOTE_MS = 500;
constexpr uint32_t WATCHDOG_SECONDES = 5;
