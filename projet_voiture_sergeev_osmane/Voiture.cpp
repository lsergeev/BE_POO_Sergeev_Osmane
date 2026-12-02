/*********************************************************************
 * @file  Voiture.cpp
 * @author L. Sergeev, J. Osmane
 * @brief Logique de conduite de la voiture
 *********************************************************************/
#include "Voiture.h"
#include "Config.h"
#include <iterator>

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
    tableBip_(),
    consigneDemandee_(0),
    seuilCm_(recul::SEUIL_ARRET_DEFAUT_CM),
    derniereCommandeMs_(0),
    enSecurite_(false),
    commandeRecue_(false),
    bloque_(false)
{
  for (const recul::PointBip& point : recul::POINTS_BIP)
  {
    tableBip_[point.distanceCm] = point.periodeMs;
  }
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
  // en signé : la commande peut arriver après la lecture de maintenantMs dans run(),
  // en non signé la différence devenait énorme et on coupait à chaque commande
  const int32_t depuisCommandeMs = static_cast<int32_t>(maintenantMs - derniereCommandeMs_);
  if (commandeRecue_ && !enSecurite_
      && depuisCommandeMs >= static_cast<int32_t>(securite::TIMEOUT_COMMANDE_MS))
  {
    Serial.println(F("Plus de commande : arret"));
    miseEnSecurite();
  }

  moteur_.setConsigne(gererRecul());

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

int Voiture::gererRecul()
{
  const bool avance = consigneDemandee_ > 0 || moteur_.vitesse() > 0;
  const bool recule = consigneDemandee_ < 0 || moteur_.vitesse() < 0;
  feuxRecul_.commuter(recule && !avance);

  bool capteurOk = true;
  uint16_t distance = 0;
  try
  {
    distance = radar_.distanceCm();
  }
  catch (const ErreurMesure&)
  {
    capteurOk = false;
  }

  if (!capteurOk)
  {
    // on ne voit plus rien derrière : pas de recul du tout
    bloque_ = false;
    if (moteur_.vitesse() < 0)
    {
      moteur_.arretImmediat();
    }
    buzzer_.silence();
    return consigneDemandee_ < 0 ? 0 : consigneDemandee_;
  }

  // blocage sous le seuil, on débloque seulement au-dessus de seuil + hystérésis
  if (!bloque_ && recule && distance <= seuilCm_)
  {
    bloque_ = true;
    moteur_.arretImmediat();  // sans rampe, sinon on finit dans l'obstacle
    Serial.println(F("Obstacle : recul bloque"));
  }
  else if (bloque_ && distance > seuilCm_ + recul::HYSTERESIS_CM)
  {
    bloque_ = false;
  }

  // bip selon la distance seulement, qu'on recule ou pas
  // continu si on force en arrière contre l'obstacle ou s'il est collé
  if ((bloque_ && consigneDemandee_ < 0) || distance <= recul::DISTANCE_BIP_CONTINU_CM)
  {
    buzzer_.continu();
  }
  else
  {
    buzzer_.bipPeriodique(periodeBip(distance));  // 0 : trop loin, silence
  }

  int consigne = consigneDemandee_;
  if (consigne < 0)
  {
    if (bloque_)
    {
      consigne = 0;
    }
    else if (distance < recul::DISTANCE_LIMITATION_CM)
    {
      consigne = std::max(consigne, -static_cast<int>(recul::VITESSE_RECUL_PROCHE));
    }
  }
  return consigne;
}

uint16_t Voiture::periodeBip(uint16_t distance) const
{
  // premier point à une distance >= la nôtre
  const auto apres = tableBip_.lower_bound(distance);
  if (apres == tableBip_.end())
  {
    return 0;
  }
  if (apres == tableBip_.begin())
  {
    return apres->second;
  }
  // interpolation linéaire avec le point d'avant
  const auto avant = std::prev(apres);
  const int32_t dx = apres->first - avant->first;
  const int32_t dy = apres->second - avant->second;
  return static_cast<uint16_t>(avant->second + (distance - avant->first) * dy / dx);
}

ModeConduite Voiture::mode() const
{
  if (enSecurite_)
  {
    return ModeConduite::SECURITE;
  }
  if (bloque_ && consigneDemandee_ <= 0)
  {
    return ModeConduite::BLOQUE;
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
