/*********************************************************************
 * @file  Actionneur.h
 * @author L. Sergeev, J. Osmane
 * @brief Classe de base abstraite des actionneurs
 *********************************************************************/
#ifndef PERIPHERIQUES_IOT_ACTIONNEUR_H_
#define PERIPHERIQUES_IOT_ACTIONNEUR_H_

#include "Peripherique.h"

// classe mère des actionneurs
class Actionneur : public Peripherique
{
  public:
    using Peripherique::Peripherique;

    // remet l'actionneur dans un état sûr
    virtual void arreter() = 0;
};

#endif
