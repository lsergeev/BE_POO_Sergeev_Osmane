/*********************************************************************
 * @file  MoteurCC.h
 * @author L. Sergeev, J. Osmane
 * @brief Moteur à courant continu : rampe et pause avant inversion
 *********************************************************************/
#ifndef PERIPHERIQUES_IOT_MOTEUR_CC_H_
#define PERIPHERIQUES_IOT_MOTEUR_CC_H_

#include "Actionneur.h"

// rampe et pause avant inversion, pour n'importe quel pont en H
class MoteurCC : public Actionneur
{
  public:
    static constexpr int POURCENT_MAX = 100;  // vitesse maximale (en %)

    MoteurCC(const char* nom, uint8_t broche, uint16_t penteAcceleration,
             uint16_t penteDeceleration, uint16_t pauseInversionMs);

    // consigne de -100 à 100 %
    void setConsigne(int pourcent);

    int8_t consigne() const { return consigne_; }
    // vitesse vraiment envoyée au moteur
    int8_t vitesse() const { return vitesseAppliquee_; }
    bool enPauseInversion() const { return enPause_; }

    // consigne à 0, ralentit avec la rampe
    void arreter() override;
    // arrêt direct, sans rampe
    void arretImmediat();
    void update(uint32_t maintenantMs) override;

  protected:
    void verifierConfiguration() const override;
    void decrireDetails(Print& sortie) const override;

    // à écrire dans la classe fille selon le pont
    virtual void appliquer(int8_t vitesse) = 0;

  private:
    static int signe(float valeur);
    void envoyer();

    int8_t consigne_;  // consigne en %
    float vitesse_;  // vitesse calculée par la rampe
    int8_t vitesseAppliquee_;  // dernière vitesse envoyée au pont
    uint16_t penteAcceleration_;  // %/s
    uint16_t penteDeceleration_;  // %/s
    uint16_t pauseInversionMs_;  // ms à l'arrêt avant de changer de sens
    uint32_t dernierUpdateMs_;  // date du dernier update()
    bool premierUpdate_;  // pas encore de dernierUpdateMs_ valable
    int dernierSens_;  // sens du dernier mouvement (-1, 0 ou 1)
    uint32_t arretDepuisMs_;  // date à laquelle la vitesse est tombée à 0
    bool enPause_;  // pause d'inversion en cours
};

#endif
