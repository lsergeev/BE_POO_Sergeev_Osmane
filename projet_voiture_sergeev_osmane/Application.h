/*********************************************************************
 * @file  Application.h
 * @author L. Sergeev, J. Osmane
 * @brief Fichier header de l'application (chef d'orchestre)
 *********************************************************************/
#ifndef APPLICATION_H_
#define APPLICATION_H_

#include <PeripheriquesIoT.h>
#include "Protocole.h"
#include "ServeurPilotage.h"

/** Classe Application */
class Application
{
  public :
    /** Constructeur par defaut */
    Application();
    ~Application();
    /** Fonction d'initialisation de l'application */
    void init(void);
    /** Fonction de lancement de l'application */
    void run(void);

  private :
    void traiterCommande(const Commande& commande);
    // liaison perdue : on arrête tout
    void miseEnSecurite();
    ModeConduite mode() const;
    void envoyerEtat();

    Led ledEtat_;  // LED bleue de la carte : état du système
    MoteurBTS7960 moteur_;  // propulsion
    Servomoteur direction_;  // direction
    ServeurPilotage serveur_;  // Wi-Fi, page et WebSocket
    Commande derniereCommande_;  // pour n'afficher que les changements
    uint32_t derniereCommandeMs_;  // date de la dernière commande de conduite
    uint32_t dernierEtatMs_;  // date du dernier envoi de l'état
    bool enSecurite_;  // vrai tant qu'aucune commande n'arrive
    bool initialisee_;  // vrai si init() a réussi
};
#endif
