/*********************************************************************
 * @file  CapteurUltrason.h
 * @author L. Sergeev, J. Osmane
 * @brief Télémètre à ultrasons à broche unique (Grove Ultrasonic Ranger)
 *********************************************************************/
#ifndef PERIPHERIQUES_IOT_CAPTEUR_ULTRASON_H_
#define PERIPHERIQUES_IOT_CAPTEUR_ULTRASON_H_

#include "Capteur.h"
#include "FiltreMedian.h"

// capteur ultrason, l'écho est mesuré par interruption
class CapteurUltrason : public Capteur
{
  public:
    static constexpr size_t TAILLE_FILTRE = 5;  // valeurs pour la médiane

    CapteurUltrason(const char* nom, uint8_t broche, uint32_t periodeMs,
                    uint16_t porteeMaxCm, uint8_t echecsMax);

    ~CapteurUltrason() override;

    // distance en cm, lève ErreurMesure si le capteur est KO
    uint16_t distanceCm() const;

    bool estFiable() const;
    uint8_t echecsConsecutifs() const { return echecs_; }
    const char* type() const override { return "CapteurUltrason"; }

  protected:
    void verifierConfiguration() const override;
    void initialiser() override;
    void acquerir(uint32_t maintenantMs) override;
    void decrireDetails(Print& sortie) const override;

  private:
    // interruption sur les fronts de l'écho
    static void IRAM_ATTR isrEcho(void* arg);
    void declencher();
    void exploiterEcho();
    void signalerEchec();

    FiltreMedian<uint16_t, TAILLE_FILTRE> filtre_;  // médiane des mesures
    uint16_t porteeMaxCm_;  // saturation de la distance
    uint8_t echecsMax_;  // seuil de défaut
    uint8_t echecs_;  // échecs consécutifs
    bool mesureEnCours_;  // une impulsion a été envoyée
    volatile uint32_t debutEchoUs_;  // front montant (ISR)
    volatile uint32_t finEchoUs_;  // front descendant (ISR)
    volatile bool frontMontant_;  // front montant vu (ISR)
    volatile bool echoTermine_;  // front descendant vu (ISR)
};

#endif
