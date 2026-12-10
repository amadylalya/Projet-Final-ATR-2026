/*
 * Fichier : Intersection.h
 * Auteur  : [TON NOM]
 * Role    : Regroupe les feux de l'intersection et definit la sequence
 *           sous forme d'un tableau de phases.
 */
#pragma once
#include <Arduino.h>
#include "FeuVehicule.h"
#include "FeuPieton.h"
#include "types.h"

// Une phase = un etat complet de l'intersection pendant une duree donnee.
struct Phase {
  const char* nom;
  EtatFeu     etatA;
  EtatFeu     etatB;
  EtatFeu     etatC;
  EtatPieton  pietonsEstOuest; // PA4/PA6 : actives avec PA1/PC2
  EtatPieton  pietonsNordSud; // PA5/PA7 : actives avec PC6
  uint32_t    dureeMs;
};

class Intersection {
 public:
  Intersection();

  void begin();                         // initialise tout et met tout au rouge
  void appliquerPhase(uint8_t index);
  void toutRouge(bool allume = true);
  void restaurerPhase(uint8_t index, uint8_t clignotants);
  void actualiserPietons();             // fait clignoter les verts pietons

  // Copie des commandes reelles, appelee uniquement par la tache Intersection.
  void lireEtatWeb(uint8_t (&feux)[3], uint8_t& pietons, uint8_t& clignotants) const;

  static uint8_t nbPhases();
  static const Phase& phase(uint8_t index);

 private:
  FeuVehicule _feuA;
  FeuVehicule _feuB;
  FeuVehicule _feuC;
  FeuPieton   _pieton1;
  FeuPieton   _pieton2;
  FeuPieton   _pieton3;
  FeuPieton   _pieton4;
};
