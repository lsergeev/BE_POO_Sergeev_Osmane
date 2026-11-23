/*********************************************************************
 * @file  Servomoteur.h
 * @author L. Sergeev, J. Osmane
 * @brief Servomoteur de direction commandé en pourcentage autour d'un neutre
 *********************************************************************/
#ifndef PERIPHERIQUES_IOT_SERVOMOTEUR_H_
#define PERIPHERIQUES_IOT_SERVOMOTEUR_H_

#include <Servo.h>
#include "Actionneur.h"

// servo de direction, en % autour du neutre
class Servomoteur : public Actionneur
{
  public:
    static constexpr int POURCENT_MAX = 100;  // braquage maximal (en %)
    static constexpr uint8_t ANGLE_MAX = 180;  // course d'un servo standard (degrés)

    Servomoteur(const char* nom, uint8_t broche, uint8_t angleNeutre, uint8_t amplitude,
                uint16_t impulsionMinUs, uint16_t impulsionMaxUs);

    // de -100 (gauche) à 100 (droite)
    void orienter(int pourcent);

    int8_t orientation() const { return orientation_; }
    uint8_t angle() const;

    // retour au neutre
    void arreter() override;
    const char* type() const override { return "Servomoteur"; }

  protected:
    void verifierConfiguration() const override;
    void initialiser() override;
    void decrireDetails(Print& sortie) const override;

  private:
    Servo servo_;  // pilote du core ESP8266
    uint8_t angleNeutre_;  // degrés
    uint8_t amplitude_;  // degrés
    uint16_t impulsionMinUs_;  // µs pour 0°
    uint16_t impulsionMaxUs_;  // µs pour 180°
    int8_t orientation_;  // % courant
};

#endif
