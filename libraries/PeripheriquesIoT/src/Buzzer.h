/*********************************************************************
 * @file  Buzzer.h
 * @author L. Sergeev, J. Osmane
 * @brief Buzzer piézo : bips ponctuels, bips périodiques, son continu
 *********************************************************************/
#ifndef PERIPHERIQUES_IOT_BUZZER_H_
#define PERIPHERIQUES_IOT_BUZZER_H_

#include "Actionneur.h"

// buzzer géré avec tone(), sans delay
class Buzzer : public Actionneur
{
  public:
    Buzzer(const char* nom, uint8_t broche, uint16_t frequenceHz, uint16_t dureeBipMs);

    // un bip qui passe devant le bip de fond
    void bip(uint16_t dureeMs);
    void bip(uint16_t dureeMs, uint16_t frequenceHz);
    // bip qui se répète
    void bipPeriodique(uint16_t periodeMs);
    // son continu
    void continu();
    // coupe le bip de fond
    void silence();

    bool sonne() const { return sonActif_; }

    // coupe tout
    void arreter() override;
    void update(uint32_t maintenantMs) override;
    const char* type() const override { return "Buzzer"; }

  protected:
    void verifierConfiguration() const override;
    void initialiser() override;
    void decrireDetails(Print& sortie) const override;

  private:
    enum class Fond : uint8_t { SILENCE, PERIODIQUE, CONTINU };

    // appelle tone() seulement si ça change
    void appliquer(bool actif, uint16_t frequenceHz);

    uint16_t frequenceHz_;  // fréquence par défaut
    uint16_t dureeBipMs_;  // durée d'un bip périodique
    Fond fond_;  // son de fond
    uint16_t periodeMs_;  // période du fond PERIODIQUE
    uint32_t debutCycleMs_;  // origine du cycle périodique
    bool bipPonctuel_;  // bip prioritaire en cours
    uint32_t finBipMs_;  // fin du bip prioritaire
    uint16_t frequenceBipHz_;  // fréquence du bip prioritaire
    bool sonActif_;  // son réellement émis
    uint16_t frequenceActiveHz_;  // fréquence réellement émise
};

#endif
