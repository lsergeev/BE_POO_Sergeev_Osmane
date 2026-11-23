/*********************************************************************
 * @file  Erreurs.h
 * @author L. Sergeev, J. Osmane
 * @brief Exceptions levées par la bibliothèque PeripheriquesIoT
 *********************************************************************/
#ifndef PERIPHERIQUES_IOT_ERREURS_H_
#define PERIPHERIQUES_IOT_ERREURS_H_

#include <stdexcept>
#include <string>
#include <stdint.h>

// Le core ESP8266 compile par défaut avec -fno-exceptions : on préfère
// une erreur de compilation explicite à un programme qui s'arrête au
// premier throw.
#if !defined(__cpp_exceptions) && !defined(__EXCEPTIONS)
#error "Exceptions C++ desactivees : dans l'IDE Arduino, Outils > C++ Exceptions > Enabled (FQBN : ...:exception=enabled)"
#endif

// erreur de base de la bibliothèque
class ErreurPeripherique : public std::runtime_error
{
  public:
    explicit ErreurPeripherique(const std::string& message)
      : std::runtime_error(message) {}
};

// broche interdite ou sans PWM
class ErreurBroche : public ErreurPeripherique
{
  public:
    ErreurBroche(const std::string& message, uint8_t broche)
      : ErreurPeripherique(message), broche_(broche) {}

    uint8_t broche() const { return broche_; }

  private:
    uint8_t broche_;
};

// capteur débranché ou qui ne répond plus
class ErreurMesure : public ErreurPeripherique
{
  public:
    explicit ErreurMesure(const std::string& message)
      : ErreurPeripherique(message) {}
};

#endif
