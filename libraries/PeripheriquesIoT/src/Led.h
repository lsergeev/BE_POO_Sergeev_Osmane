/*********************************************************************
 * @file  Led.h
 * @author L. Sergeev, J. Osmane
 * @brief LED (ou groupe de LED sur une même broche) tout-ou-rien
 *********************************************************************/
#ifndef PERIPHERIQUES_IOT_LED_H_
#define PERIPHERIQUES_IOT_LED_H_

#include "Actionneur.h"

// LED simple, actifBas pour les LEDs câblées à l'envers
class Led : public Actionneur
{
  public:
    Led(const char* nom, uint8_t broche, bool actifBas = false);

    void allumer();
    void eteindre();
    void commuter(bool allumee);
    void basculer();
    // periodeMs = temps allumée + éteinte
    void clignoter(uint32_t periodeMs);

    bool estAllumee() const { return allumee_; }
    bool clignote() const { return periodeClignotementMs_ != 0; }

    void arreter() override;
    void update(uint32_t maintenantMs) override;
    const char* type() const override { return "Led"; }

  protected:
    void initialiser() override;
    void decrireDetails(Print& sortie) const override;

  private:
    void ecrire(bool allumee);

    bool actifBas_;  // logique inversée
    bool allumee_;  // état courant
    uint32_t periodeClignotementMs_;  // 0 : pas de clignotement
    uint32_t dernierBasculementMs_;  // date du dernier changement d'état
};

#endif
