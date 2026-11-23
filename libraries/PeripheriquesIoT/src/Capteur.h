/*********************************************************************
 * @file  Capteur.h
 * @author L. Sergeev, J. Osmane
 * @brief Classe de base abstraite des capteurs à acquisition périodique
 *********************************************************************/
#ifndef PERIPHERIQUES_IOT_CAPTEUR_H_
#define PERIPHERIQUES_IOT_CAPTEUR_H_

#include "Peripherique.h"

// classe mère des capteurs, mesure toutes les X ms
class Capteur : public Peripherique
{
  public:
    Capteur(const char* nom, uint8_t broche, uint32_t periodeMs);

    // appelle acquerir() quand c'est l'heure
    void update(uint32_t maintenantMs) override;

    uint32_t periodeMs() const { return periodeMs_; }

  protected:
    // une mesure (ne doit pas bloquer)
    virtual void acquerir(uint32_t maintenantMs) = 0;

  private:
    uint32_t periodeMs_;  // période d'acquisition
    uint32_t derniereAcquisitionMs_;  // date de la dernière acquisition
    bool premiereAcquisition_;  // vrai tant qu'aucune acquisition n'a eu lieu
};

#endif
