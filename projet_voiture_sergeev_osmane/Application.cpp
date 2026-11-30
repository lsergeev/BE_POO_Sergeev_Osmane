/*********************************************************************
 * @file  Application.cpp
 * @author L. Sergeev, J. Osmane
 * @brief Fichier source de l'application
 *********************************************************************/
#include "Application.h"
#include "Config.h"

Application::Application()
  : ledEtat_("etat", config::broches::LED_ETAT, config::eclairage::LED_ETAT_ACTIF_BAS),
    voiture_(),
    serveur_(),
    derniereCommande_(),
    dernierEtatMs_(0),
    initialisee_(false)
{
}

Application::~Application()
{
}

void Application::init(void)
{
  // RX est réservée aux feux de recul : liaison série en émission seule.
  Serial.begin(config::serie::VITESSE_BAUD, SERIAL_8N1, SERIAL_TX_ONLY);
  Serial.println();
  Serial.println(F("=== projet_voiture_sergeev_osmane ==="));

  try
  {
    ledEtat_.begin();
    voiture_.begin();
    serveur_.surCommande([this](const Commande& commande) { traiterCommande(commande); });
    serveur_.surDeconnexion([this]() { voiture_.miseEnSecurite(); });
    serveur_.begin();
    ledEtat_.clignoter(config::eclairage::PERIODE_ATTENTE_MS);
    initialisee_ = true;
  }
  catch (const std::exception& e)
  {
    // ErreurPeripherique (broche, config) ou erreur du Wi-Fi : on ne pilote pas.
    Serial.print(F("Erreur d'initialisation : "));
    Serial.println(e.what());
    if (Peripherique::estBrocheValide(config::broches::LED_ETAT))
    {
      pinMode(config::broches::LED_ETAT, OUTPUT);
    }
  }

  Serial << ledEtat_;
  Serial.println();
  voiture_.afficherInventaire(Serial);
}

void Application::run(void)
{
  const uint32_t maintenant = millis();
  if (initialisee_)
  {
    serveur_.update();
    voiture_.update(maintenant);

    // LED fixe quand quelqu'un pilote, clignotement lent sinon
    if (serveur_.clientConnecte())
    {
      ledEtat_.allumer();
    }
    else
    {
      ledEtat_.clignoter(config::eclairage::PERIODE_ATTENTE_MS);
    }
    ledEtat_.update(maintenant);

    if (maintenant - dernierEtatMs_ >= config::reseau::PERIODE_ETAT_MS)
    {
      dernierEtatMs_ = maintenant;
      serveur_.diffuser(voiture_.etat());
    }
  }
  else if (Peripherique::estBrocheValide(config::broches::LED_ETAT))
  {
    // Clignotement rapide d'erreur, sans dépendre d'un objet non initialisé.
    const bool allumee = (maintenant / (config::eclairage::PERIODE_ERREUR_MS / 2)) % 2 == 0;
    digitalWrite(config::broches::LED_ETAT,
                 (allumee != config::eclairage::LED_ETAT_ACTIF_BAS) ? HIGH : LOW);
  }
}

void Application::traiterCommande(const Commande& commande)
{
  if (commande != derniereCommande_)
  {
    Serial.printf("Commande %d : v=%d d=%d val=%u\n", static_cast<int>(commande.type),
                  commande.vitesse, commande.direction, commande.valeur);
    derniereCommande_ = commande;
  }
  voiture_.appliquer(commande);
}
