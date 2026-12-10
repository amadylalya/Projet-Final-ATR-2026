/*
 * Fichier : types.h
 * Auteur  : [TON NOM]
 * Role    : Types communs (etats des feux).
 */
#pragma once
#include <stdint.h>

enum class EtatFeu : uint8_t {
  ETEINT,
  ROUGE,
  JAUNE,
  VERT,
  ROUGE_FLECHE    // fleche verte de virage a gauche, feu rouge eteint
};

enum class EtatPieton : uint8_t {
  ARRET,          // rouge
  MARCHE,         // vert fixe
  CLIGNOTE        // vert clignotant (fin de traversee)
};
