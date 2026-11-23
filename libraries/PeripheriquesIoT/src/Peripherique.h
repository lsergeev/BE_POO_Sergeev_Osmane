/*********************************************************************
 * @file  Peripherique.h
 * @author L. Sergeev, J. Osmane
 * @brief Classe de base abstraite de tous les capteurs et actionneurs
 *********************************************************************/
#ifndef PERIPHERIQUES_IOT_PERIPHERIQUE_H_
#define PERIPHERIQUES_IOT_PERIPHERIQUE_H_

#include <Arduino.h>
#include "Erreurs.h"

// classe mère de tous les capteurs et actionneurs
class Peripherique
{
  public:
    Peripherique(const char* nom, uint8_t broche);

    virtual ~Peripherique() = default;

    Peripherique(const Peripherique&) = delete;
    Peripherique& operator=(const Peripherique&) = delete;

    // vérifie la config puis initialise, peut lever une exception
    void begin();

    // à appeler à chaque tour de loop()
    virtual void update(uint32_t maintenantMs);

    // affiche le périphérique sur une ligne
    void decrire(Print& sortie) const;

    virtual const char* type() const = 0;

    const char* nom() const { return nom_; }
    uint8_t broche() const { return broche_; }
    bool estPret() const { return pret_; }

    // GPIO6 à 11 = flash, interdites
    static bool estBrocheValide(uint8_t broche);
    // pas de PWM sur GPIO16
    static bool estBrochePwm(uint8_t broche);

  protected:
    virtual void verifierConfiguration() const;

    // pinMode etc, appelée par begin()
    virtual void initialiser() = 0;

    virtual void decrireDetails(Print& sortie) const;

    void exigerBrocheValide(uint8_t broche) const;
    void exigerPwm(uint8_t broche) const;

    const char* nom_;  // nom lisible
    uint8_t broche_;  // broche GPIO principale
    bool pret_;  // vrai après begin() réussi
};

// pour pouvoir écrire Serial << moteur << servo
Print& operator<<(Print& sortie, const Peripherique& p);

#endif
