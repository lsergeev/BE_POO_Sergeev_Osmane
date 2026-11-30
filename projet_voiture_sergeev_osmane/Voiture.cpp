/*********************************************************************
 * @file  Voiture.cpp
 * @author L. Sergeev, J. Osmane
 * @brief Logique de conduite de la voiture
 *********************************************************************/
#include "Voiture.h"
#include "Config.h"

using namespace config;

Voiture::Voiture()
  : moteur_("propulsion", broches::MOTEUR_RPWM, broches::MOTEUR_LPWM, broches::MOTEUR_ENABLE,
            moteur::FREQUENCE_PWM_HZ, moteur::PENTE_ACCELERATION, moteur::PENTE_DECELERATION,
            moteur::PAUSE_INVERSION_MS),
    direction_("direction", broches::SERVO, direction::ANGLE_NEUTRE, direction::AMPLITUDE,
               direction::IMPULSION_MIN_US, direction::IMPULSION_MAX_US),
    radar_("radar", broches::ULTRASON, ultrason::PERIODE_MESURE_MS, ultrason::PORTEE_MAX_CM,
           ultrason::ECHECS_MAX),
    buzzer_("buzzer", broches::BUZZER, son::FREQUENCE_BIP_HZ, son::DUREE_BIP_MS),
    phares_("phares", broches::PHARES, eclairage::PHARES_ACTIF_BAS),
    feuxRecul_("feux-recul", broches::FEUX_RECUL, eclairage::FEUX_RECUL_ACTIF_BAS),
    // ordre du begin() : la direction d'abord (roues droites), le moteur en dernier
    peripheriques_{&direction_, &phares_, &feuxRecul_, &buzzer_, &radar_, &moteur_},
    actionneurs_{&moteur_, &direction_, &buzzer_, &phares_, &feuxRecul_},
    consigneDemandee_(0),
    seuilCm_(recul::SEUIL_ARRET_DEFAUT_CM),
    derniereCommandeMs_(0),
    enSecurite_(false),
    commandeRecue_(false)
{
}

void Voiture::begin()
{
  for (Peripherique* p : peripheriques_)
  {
    p->begin();
  }
}

void Voiture::appliquer(const Commande& commande)
{
  switch (commande.type)
  {
    case TypeCommande::CONDUITE:
      derniereCommandeMs_ = millis();
      enSecurite_ = false;
      commandeRecue_ = true;
      consigneDemandee_ = commande.vitesse;
      direction_.orienter(commande.direction);
      break;
    case TypeCommande::PHARES:
      phares_.commuter(commande.valeur != 0);
      break;
    case TypeCommande::KLAXON:
      buzzer_.bip(son::DUREE_KLAXON_MS, son::FREQUENCE_KLAXON_HZ);
      break;
    case TypeCommande::SEUIL:
      seuilCm_ = commande.valeur;
      break;
  }
}

void Voiture::update(uint32_t maintenantMs)
{
  // chien de garde : la page envoie une commande toutes les 100 ms
  if (commandeRecue_ && !enSecurite_
      && maintenantMs - derniereCommandeMs_ >= securite::TIMEOUT_COMMANDE_MS)
  {
    Serial.println(F("Plus de commande : arret"));
    miseEnSecurite();
  }

  moteur_.setConsigne(consigneDemandee_);

  for (Peripherique* p : peripheriques_)
  {
    p->update(maintenantMs);
  }
}

void Voiture::miseEnSecurite()
{
  enSecurite_ = true;
  consigneDemandee_ = 0;
  for (Actionneur* a : actionneurs_)
  {
    a->arreter();
  }
}

ModeConduite Voiture::mode() const
{
  if (enSecurite_)
  {
    return ModeConduite::SECURITE;
  }
  if (moteur_.vitesse() > 0)
  {
    return ModeConduite::AVANT;
  }
  if (moteur_.vitesse() < 0)
  {
    return ModeConduite::ARRIERE;
  }
  return ModeConduite::ARRET;
}

EtatVoiture Voiture::etat() const
{
  EtatVoiture e;
  e.vitesse = moteur_.vitesse();
  e.consigne = consigneDemandee_;
  e.direction = direction_.orientation();
  e.seuilCm = seuilCm_;
  e.phares = phares_.estAllumee();
  e.feuxRecul = feuxRecul_.estAllumee();
  e.mode = mode();
  try
  {
    e.distanceCm = static_cast<int16_t>(radar_.distanceCm());
    e.capteurOk = true;
  }
  catch (const ErreurMesure&)
  {
    e.distanceCm = -1;
    e.capteurOk = false;
  }
  return e;
}

void Voiture::afficherInventaire(Print& sortie) const
{
  for (const Peripherique* p : peripheriques_)
  {
    sortie << *p;
    sortie.println();
  }
}
