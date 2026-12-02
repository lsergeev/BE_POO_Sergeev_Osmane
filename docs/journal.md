# Journal de projet

Ce qu'on a fait à chaque séance, ce qui a coincé et comment on l'a réglé. Ça servira pour le rapport.

On ne va pas se mentir : on n'est pas des pros de l'ESP8266. On avance par petits bouts, on teste sur la carte et on corrige.

## Étape 0 : architecture

- On a lu le sujet et le template (un sketch `project_name/` avec une classe `Application`).
- On a séparé le code en deux : la bibliothèque `PeripheriquesIoT` et l'appli.
- On a écrit la traçabilité, les cas d'utilisation, les diagrammes, le brochage, le protocole et le planning.

À vérifier : la tension des ports Grove (pas dans la doc), le fil RX du port UART, et R_EN du BTS7960.

## Séance 1 : outils et composants du kit

**Fait :**
- Sketch renommé en `projet_voiture_sergeev_osmane/` (l'IDE veut le même nom pour le dossier et le `.ino`).
- Core esp8266 3.1.2 installé, scripts de compilation qui plantent au moindre warning.
- `Config.h` avec toutes les constantes.
- Bibliothèque : `Peripherique`, `Capteur`, `Actionneur`, `Led`, `Buzzer`, `Servomoteur`, `CapteurUltrason`, `FiltreMedian` et les exceptions.
- 4 programmes de test.
- Résultat : tout compile sans warning (36 % de RAM, 27 % de flash).

**Problèmes :**

*Exceptions désactivées par défaut.* Si on oublie l'option dans l'IDE, l'erreur est incompréhensible. On a mis un `#error` qui dit quelle option cocher. Testé, ça marche.

*Exception avant `setup()`.* Nos objets sont globaux, donc créés avant `setup()`. Une exception levée à ce moment-là, personne ne peut l'attraper. Du coup, les constructeurs ne vérifient rien : tout se fait dans `begin()`.

*`pulseIn` bloque.* Jusqu'à 30 ms, pendant lesquelles le serveur web ne répond plus. On mesure l'écho par interruption à la place. Piège : il faut couper l'interruption pendant qu'on envoie l'impulsion, sinon on prend notre propre signal pour un écho.

*Pas d'obstacle ou capteur mort ?* Dans les deux cas, on n'a pas de distance. La différence : sans obstacle il y a quand même un écho (très long), alors qu'avec un capteur débranché il n'y a rien. Après 5 échecs, on lève `ErreurMesure`.

*Le bip qui grésille.* `bipPeriodique()` est appelé à chaque tour de boucle. Si ça relance le bip à chaque fois, on n'entend qu'un grésillement. Donc on ne fait rien si la période n'a pas changé.

**Reste à faire sur la carte :** mesures au multimètre, distance à la règle, calibration du servo.

## Entre les séances 1 et 2 : moteur et protocole

**Fait :**
- `MoteurCC` : la rampe (200 %/s pour accélérer, 400 %/s pour freiner) et la pause de 300 ms à l'arrêt avant de changer de sens.
- `MoteurBTS7960` : juste le PWM sur RPWM/LPWM et la broche EN. La bibliothèque est complète.
- `TestMoteur` : avant, arrière direct (pour voir la pause), arrêt, puis arrêt immédiat. Ça marche avec 2 LEDs sur D1 et D2, pas besoin du vrai moteur. La vitesse sort au format du traceur série.
- `Protocole` : décodage des messages de la page (`C`, `P`, `K`, `S`) et état en JSON. Le serveur Wi-Fi n'est pas encore fait.
- Tout compile sans warning (6 programmes).

**Problèmes :**

*Inverser le sens d'un coup.* Si la consigne passe de +60 à -60, il ne faut pas que la vitesse traverse 0 sans s'arrêter. Du coup, on vise d'abord 0, et une fois à l'arrêt on attend 300 ms avant de repartir. Si la voiture était déjà arrêtée depuis longtemps, pas de pause.

*`analogWriteFreq` est globale.* Sur l'ESP8266, la fréquence PWM est la même pour toutes les sorties `analogWrite`. Ça ne gêne pas le servo ni le buzzer (ils ont leur propre générateur), mais c'est noté dans le code.

*Messages tordus.* `C 50-20`, `K 1` ou `C 101 0` doivent être refusés. On a testé une vingtaine de messages, bons et mauvais, et chaque mauvais lève une `ErreurProtocole` avec la raison. Pour le JSON d'erreur, on remplace les guillemets dans la raison, sinon la page ne pourrait pas le lire.

**Reste à faire :** serveur Wi-Fi + WebSocket, première page, et brancher le tout dans `Application`.

## Séance 2 : premier pilotage depuis le téléphone

**Fait :**
- WebSockets 2.7.2 installé (la seule bibliothèque externe).
- `ServeurPilotage` : point d'accès `VoitureRC`, la page sur le port 80, le WebSocket sur le port 81. Un seul conducteur, le deuxième est refusé.
- Première page : deux curseurs qui reviennent à 0 quand on les lâche, envoi de `C v d` toutes les 100 ms, affichage de l'état.
- `Application` : le moteur et le servo suivent les curseurs. Les commandes ne s'affichent sur le port série que quand elles changent (`operator!=` de `Commande`).
- Chien de garde : plus de commande depuis 500 ms, ou déconnexion, et la voiture s'arrête.
- LED bleue : clignote quand personne ne pilote, fixe quand quelqu'un est connecté.

**Problèmes :**

*Les rappels du serveur.* Le serveur ne doit pas connaître la voiture. Du coup, il appelle des `std::function` que `Application` branche avec des lambdas. Ça marche bien, et le serveur reste réutilisable.

*Le message trop long.* Le WebSocket donne un tableau d'octets sans `\0` à la fin. On le recopie dans un tampon à nous, coupé à 33 caractères : si c'était plus long, `decoder()` le refuse de toute façon.

*Un 2e téléphone.* Sans limite, deux personnes pourraient piloter en même temps. Le 2e reçoit `occupe` et il est déconnecté.

**Reste à faire :** tester sur la carte avec le téléphone, faire valider par l'encadrant, puis la classe `Voiture` en séance 3.

## Séance 3 : la classe Voiture et l'aide au recul

**Fait :**
- `Voiture` : elle contient le moteur, le servo, l'ultrason, le buzzer, les phares et les feux de recul. Un `std::vector<Peripherique*>` sert à faire `begin()` et `update()` sur tout le monde d'un coup, et un `std::vector<Actionneur*>` sert à tout mettre en sécurité avec `arreter()`.
- Les commandes `P`, `K` et `S` marchent : phares, klaxon (400 ms) et seuil de recul.
- Le chien de garde est passé de `Application` à `Voiture`. `Application` ne fait plus que relier la voiture, le serveur et la LED d'état.
- Aide au recul :
  - feux de recul allumés dès qu'on recule ;
  - bip de plus en plus rapide, avec la période prise dans une `std::map` (distance max → période) et `lower_bound` ;
  - recul limité à 30 % sous 60 cm ;
  - arrêt net sous le seuil, puis bip continu. On débloque seulement au-delà du seuil + 5 cm (hystérésis), sinon ça clignoterait bloqué/débloqué autour du seuil ;
  - capteur débranché (`ErreurMesure`) : recul interdit, on peut toujours avancer.
- L'état envoyé à la page contient maintenant la distance, les phares, les feux et le mode BLOQUE.

**Problèmes :**

*Le test sur PC.* Pour tester le recul sans la voiture, on a compilé `Voiture` sur PC avec un faux `Arduino.h` qui simule les échos de l'ultrason. On a fait un scénario complet : obstacle qui se rapproche, blocage, marche avant, seuil à 40 cm, capteur débranché.

*Le bug de l'ultrason.* Grâce à ce test, on a trouvé un vrai bug. Si un front montant arrive après la fin de l'écho (un parasite par ex), il écrasait l'heure de début, et la mesure suivante donnait n'importe quoi (300 cm, donc « pas d'obstacle »). Maintenant l'interruption ignore tout ce qui arrive après la fin de l'écho, jusqu'à l'impulsion suivante.

*Arrêt sans rampe.* Quand on se bloque, on coupe le moteur d'un coup (`arretImmediat()`). Avec la rampe de freinage, on aurait continué à reculer de quelques centimètres et fini dans l'obstacle.

**Reste à faire :** les boutons phares, klaxon et seuil sur la page, la jauge de distance, et tout tester sur la vraie voiture.

## Tests sur la carte

**Fait :**
- LED (LED Grove sur D8 à la place des phares), buzzer sur D7, ultrason sur D6 et servo sur D5 : les 4 tests marchent sur la carte.
- Bip de recul revu : rien au-delà de 30 cm, puis de plus en plus rapide jusqu'à 3 cm, et continu en dessous. Il ne dépend que de la distance : il bipe même si on ne recule pas, comme dans notre test sur table. Continu aussi si on pousse en arrière alors qu'on est bloqué. La `std::map` contient maintenant des points (distance → période) et on interpole entre les deux points qui encadrent la distance.

**Problèmes :**

*La LED qui ne s'allumait pas.* Elle était montée à l'envers sur le module Grove. Le programme marchait, le moniteur série le montrait bien.

*Le servo qui convulse.* Fluide avec TestServo, mais avec l'appli il faisait des allers-retours entre la position demandée et le neutre. Dans le moniteur série, « Plus de commande : arret » s'affichait toutes les 100 ms. `run()` lit `millis()` au début, puis le serveur reçoit la commande et `appliquer()` note un `millis()` un peu plus grand. Dans `update()`, `maintenant - derniereCommandeMs_` était négatif, donc énorme en `uint32_t`, et le chien de garde coupait à chaque commande. Maintenant la différence est en signé. Ça aurait aussi coupé le moteur toutes les 100 ms. Sur PC on ne le voyait pas car `millis()` n'avançait pas pendant la réception.

*Le rythme du bip.* Le buzzer calculait le bip avec un modulo sur la période. Comme la période change maintenant à chaque centimètre, des bips sautaient ou étaient coupés. Maintenant un nouveau cycle commence quand le précédent est fini.

*Le joystick.* Deux curseurs, c'est pas pratique à tenir avec un pouce chacun. On les a remplacés par un seul joystick, avec un socle en octogone comme un stick de manette : haut/bas pour la vitesse, gauche/droite pour la direction. La course est limitée à l'octogone, une petite zone morte au centre évite d'envoyer 3 % quand on pose le doigt, et le stick revient au centre quand on le lâche. Le message envoyé ne change pas (`C v d`).

*Le braquage.* ±35° c'était trop peu. On voulait le tripler, mais avec le neutre à 90° le servo ne peut aller que de 0 à 180°, donc on est à ±90°, le maximum.

**Reste à faire :** revérifier la direction depuis le téléphone, puis le moteur.
