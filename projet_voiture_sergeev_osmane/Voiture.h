/*********************************************************************
 * @file  Voiture.h
 * @author L. Sergeev, J. Osmane
 * @brief La voiture : tous les périphériques et la logique de conduite
 *********************************************************************/
#ifndef VOITURE_H_
#define VOITURE_H_

#include <PeripheriquesIoT.h>
#include <map>
#include <vector>
#include "Protocole.h"

// contient tous les périphériques de la voiture
class Voiture
{
  public:
    Voiture();

    // begin() de chaque périphérique, peut lever une ErreurPeripherique
    void begin();
    void appliquer(const Commande& commande);
    // à appeler à chaque tour de loop()
    void update(uint32_t maintenantMs);
    // liaison perdue : on arrête tout
    void miseEnSecurite();

    EtatVoiture etat() const;
    void afficherInventaire(Print& sortie) const;

  private:
    ModeConduite mode() const;
    // feux, bip et blocage quand on recule, renvoie la consigne autorisée
    int gererRecul();
    // période du bip pour cette distance, 0 si trop loin
    uint16_t periodeBip(uint16_t distance) const;

    MoteurBTS7960 moteur_;
    Servomoteur direction_;
    CapteurUltrason radar_;
    Buzzer buzzer_;
    Led phares_;
    Led feuxRecul_;

    // pour faire la même chose sur tous les périphériques d'un coup
    std::vector<Peripherique*> peripheriques_;
    std::vector<Actionneur*> actionneurs_;

    // distance (cm) -> période du bip (ms), on cherche avec lower_bound
    std::map<uint16_t, uint16_t> tableBip_;

    int8_t consigneDemandee_;  // ce que demande la page
    uint16_t seuilCm_;  // seuil d'arrêt en recul
    uint32_t derniereCommandeMs_;
    bool enSecurite_;  // plus de commande depuis un moment
    bool commandeRecue_;  // au moins une commande depuis le démarrage
    bool bloque_;  // obstacle trop près derrière, recul interdit
};

#endif
