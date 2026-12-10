/*
 * Fichier : pins.h
 * Auteur  : [TON NOM]
 * Role    : Attribution des broches GPIO de l'ESP32 vers la maquette.
 *           Toutes les sorties sont actives a l'etat haut (1 = LED allumee).
 */
#pragma once

// ---------- Feu A = axe OUEST (groupe "haut" de la maquette) : PA0 a PA3 ----------
#define PIN_FEU_A_ROUGE   35   // PA3
#define PIN_FEU_A_JAUNE   36   // PA2
#define PIN_FEU_A_VERT    37   // PA1
#define PIN_FEU_A_FLECHE  38   // PA0 (virage a gauche)

// ---------- Feu B = axe EST (groupe "bas" de la maquette) : PC0 a PC3 ----------
#define PIN_FEU_B_ROUGE   15   // PC0
#define PIN_FEU_B_JAUNE   14   // PC1
#define PIN_FEU_B_VERT    13   // PC2
#define PIN_FEU_B_FLECHE  12   // PC3 (virage a gauche)

// ---------- Feu C = axes NORD et SUD (cables ensemble, sans fleche) : PC4 a PC6 ----------
#define PIN_FEU_C_ROUGE   11   // PC4
#define PIN_FEU_C_JAUNE   21   // PC5
#define PIN_FEU_C_VERT    19   // PC6

// ---------- Pietons (1 = vert, 0 = rouge) : PA4 a PA7 ----------
#define PIN_PIETON_1      18   // PA4 traverse OUEST
#define PIN_PIETON_2       4  // PA5 traverse NORD
#define PIN_PIETON_3      8   // PA6 traverse EST
#define PIN_PIETON_4      16   // PA7 traverse SUD

// Boutons PB de l'adaptateur raccordes a ces GPIO ESP32.
#define PIN_BOUTON_VEH_OUEST  1   // PB0 : vehicule Ouest, virage a gauche
#define PIN_BOUTON_VEH_NORD   2   // PB1 : vehicule Nord
#define PIN_BOUTON_VEH_EST    6   // PB2 : vehicule Est, virage a gauche
#define PIN_BOUTON_VEH_SUD    7   // PB3 : vehicule Sud
#define PIN_BOUTON_PIET_OUEST 9   // PB4 : traverse Ouest
#define PIN_BOUTON_PIET_NORD  10   // PB5 : traverse Nord
#define PIN_BOUTON_PIET_EST   3  // PB6 : traverse Est
#define PIN_BOUTON_PIET_SUD   39  // PB7 : traverse Sud
#define PIN_RESET_BASCULE     40  // PC7 : RAZ 74LS279 active a l'etat bas

// Ajouts proposes : boutons secs separes, entre GPIO et GND ESP32.
// Ne pas raccorder aux lignes 5 V de la carte d'interface.
#define PIN_CONFLIT          41  // interruption FALLING, conflit simule
#define PIN_URGENCE          42  // maintenir appuye pendant le passage
#define PIN_RESET_SECURITE   47  // rearmement du conflit, distinct de PC7
