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
#include "Voiture.h"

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

    Led ledEtat_;  // LED bleue de la carte : état du système
    Voiture voiture_;
    ServeurPilotage serveur_;  // Wi-Fi, page et WebSocket
    Commande derniereCommande_;  // pour n'afficher que les changements
    uint32_t dernierEtatMs_;  // date du dernier envoi de l'état
    bool initialisee_;  // vrai si init() a réussi
};
#endif
