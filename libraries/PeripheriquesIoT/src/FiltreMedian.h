/*********************************************************************
 * @file  FiltreMedian.h
 * @author L. Sergeev, J. Osmane
 * @brief Filtre médian glissant générique (modèle, entièrement dans l'en-tête)
 *********************************************************************/
#ifndef PERIPHERIQUES_IOT_FILTRE_MEDIAN_H_
#define PERIPHERIQUES_IOT_FILTRE_MEDIAN_H_

#include <array>
#include <algorithm>
#include <stdexcept>
#include <stddef.h>

// médiane des N dernières valeurs, enlève les mesures bizarres
template <typename T, size_t N>
class FiltreMedian
{
    static_assert(N > 0, "FiltreMedian : N doit etre strictement positif");

  public:
    void ajouter(T valeur)
    {
      valeurs_[prochain_] = valeur;
      prochain_ = (prochain_ + 1) % N;
      if (nb_ < N)
      {
        ++nb_;
      }
    }

    T mediane() const
    {
      if (nb_ == 0)
      {
        throw std::out_of_range("FiltreMedian : aucune valeur");
      }
      // Tant que le filtre n'est pas plein, les valeurs occupent les nb_ premières cases.
      std::array<T, N> copie = valeurs_;
      const auto fin = copie.begin() + nb_;
      const auto milieu = copie.begin() + nb_ / 2;
      std::nth_element(copie.begin(), milieu, fin);
      return *milieu;
    }

    void vider() { nb_ = 0; prochain_ = 0; }
    size_t taille() const { return nb_; }
    bool estVide() const { return nb_ == 0; }

  private:
    std::array<T, N> valeurs_{};  // tampon circulaire
    size_t prochain_ = 0;  // case de la prochaine écriture
    size_t nb_ = 0;  // nombre de valeurs valides
};

#endif
