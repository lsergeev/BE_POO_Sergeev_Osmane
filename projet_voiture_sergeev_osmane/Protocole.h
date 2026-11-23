/*********************************************************************
 * @file  Protocole.h
 * @author L. Sergeev, J. Osmane
 * @brief Messages échangés entre la page web et l'ESP (docs/protocole.md)
 *********************************************************************/
#ifndef PROTOCOLE_H_
#define PROTOCOLE_H_

#include <Arduino.h>
#include <stdexcept>
#include <string>

// message invalide, il est ignoré
class ErreurProtocole : public std::runtime_error
{
  public:
    explicit ErreurProtocole(const std::string& message)
      : std::runtime_error(message) {}
};

enum class TypeCommande : uint8_t
{
  CONDUITE,  // « C v d » : vitesse et direction
  PHARES,  // « P 0|1 »
  KLAXON,  // « K »
  SEUIL  // « S n » : seuil d'arrêt en recul (cm)
};

struct Commande
{
  TypeCommande type = TypeCommande::CONDUITE;  // type de commande
  int8_t vitesse = 0;  // CONDUITE : -100 à 100 %
  int8_t direction = 0;  // CONDUITE : -100 à 100 %
  uint16_t valeur = 0;  // PHARES (0/1) ou SEUIL (cm)

  // pour n'afficher que les commandes qui changent
  bool operator==(const Commande& autre) const;
  bool operator!=(const Commande& autre) const { return !(*this == autre); }
};

enum class ModeConduite : uint8_t
{
  ARRET,  // vitesse nulle
  AVANT,  // marche avant
  ARRIERE,  // marche arrière
  BLOQUE,  // recul bloqué par un obstacle
  SECURITE  // liaison perdue ou erreur : moteur arrêté
};

// envoyé à la page 5 fois par seconde
struct EtatVoiture
{
  int8_t vitesse = 0;  // vitesse appliquée (%)
  int8_t consigne = 0;  // consigne reçue (%)
  int8_t direction = 0;  // direction (%)
  int16_t distanceCm = -1;  // distance arrière, -1 si capteur KO
  uint16_t seuilCm = 0;  // seuil d'arrêt en recul
  bool phares = false;  // phares allumés
  bool feuxRecul = false;  // feux de recul allumés
  bool capteurOk = false;  // capteur arrière fiable
  ModeConduite mode = ModeConduite::ARRET;  // mode courant
};

// lecture des commandes et état en JSON
class Protocole
{
  public:
    static constexpr size_t TAILLE_TAMPON = 160;  // taille conseillée pour encoder()

    Protocole() = delete;

    static size_t encoder(const EtatVoiture& etat, char* tampon, size_t taille);

    static size_t encoderErreur(const char* raison, char* tampon, size_t taille);

    static const char* nomMode(ModeConduite mode);

    // lève ErreurProtocole si le message est faux
    static Commande decoder(const char* texte);

  private:
    static long lireEntier(const char*& curseur, long min, long max, const char* champ);
    static void exigerFin(const char* curseur);
};

#endif
