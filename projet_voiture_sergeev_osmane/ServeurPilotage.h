/*********************************************************************
 * @file  ServeurPilotage.h
 * @author L. Sergeev, J. Osmane
 * @brief Point d'accès Wi-Fi, page web (HTTP) et commandes (WebSocket)
 *********************************************************************/
#ifndef SERVEUR_PILOTAGE_H_
#define SERVEUR_PILOTAGE_H_

#include <ESP8266WebServer.h>
#include <WebSocketsServer.h>
#include <functional>
#include "Protocole.h"

// wifi + page + websocket, ne connaît pas la voiture
class ServeurPilotage
{
  public:
    using RappelCommande = std::function<void(const Commande&)>;
    using RappelDeconnexion = std::function<void()>;

    ServeurPilotage();

    void begin();

    void update();

    void surCommande(RappelCommande rappel) { surCommande_ = rappel; }
    void surDeconnexion(RappelDeconnexion rappel) { surDeconnexion_ = rappel; }

    void diffuser(const EtatVoiture& etat);

    bool clientConnecte() const { return conducteur_ >= 0; }
    uint32_t nbErreurs() const { return nbErreurs_; }

  private:
    void traiterEvenement(uint8_t client, WStype_t type, uint8_t* donnees, size_t longueur);
    void traiterMessage(uint8_t client, const uint8_t* donnees, size_t longueur);
    void envoyerErreur(uint8_t client, const char* raison);

    ESP8266WebServer http_;  // sert la page
    WebSocketsServer ws_;  // commandes et état
    RappelCommande surCommande_;  // vers l'application
    RappelDeconnexion surDeconnexion_;  // vers l'application
    int16_t conducteur_;  // numéro du client qui pilote, -1 si aucun
    uint32_t nbErreurs_;  // messages refusés
};

#endif
