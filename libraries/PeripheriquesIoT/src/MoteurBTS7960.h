/*********************************************************************
 * @file  MoteurBTS7960.h
 * @author L. Sergeev, J. Osmane
 * @brief Moteur CC piloté par un pont en H BTS7960 (module IBT-2)
 *********************************************************************/
#ifndef PERIPHERIQUES_IOT_MOTEUR_BTS7960_H_
#define PERIPHERIQUES_IOT_MOTEUR_BTS7960_H_

#include "MoteurCC.h"

// moteur sur pont en H BTS7960 (RPWM, LPWM, EN)
class MoteurBTS7960 : public MoteurCC
{
  public:
    static constexpr uint16_t PLAGE_PWM = 255;  // valeur analogWrite() à 100 %

    MoteurBTS7960(const char* nom, uint8_t brocheRpwm, uint8_t brocheLpwm, uint8_t brocheEnable,
                  uint32_t frequencePwmHz, uint16_t penteAcceleration,
                  uint16_t penteDeceleration, uint16_t pauseInversionMs);

    // coupe le pont, le moteur est en roue libre
    void desactiver();
    void activer();
    bool estActive() const { return active_; }

    const char* type() const override { return "MoteurBTS7960"; }

  protected:
    void verifierConfiguration() const override;
    void initialiser() override;
    void decrireDetails(Print& sortie) const override;
    void appliquer(int8_t vitesse) override;

  private:
    uint8_t brocheLpwm_;  // PWM marche arrière
    uint8_t brocheEnable_;  // R_EN + L_EN
    uint32_t frequencePwmHz_;  // fréquence PWM
    bool active_;  // pont activé
};

#endif
