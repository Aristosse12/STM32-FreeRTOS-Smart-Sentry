# Smart Sentry : surveillance avec STM32, FreeRTOS et vision par ordinateur

Système hybride de contrôle d'accès biométrique et de détection d'intrusion combinant un microcontrôleur **STM32L476RG** programmé en **C Bare-Metal sous FreeRTOS** et un moteur de vision par ordinateur en **Python (OpenCV & DeepFace)**.

## Contenu

| Dossier | Description |
|---|---|
| `v1-stm32-autonome` | STM32 seul : le bouton change de mode (sémaphore) |
| `v2-smart-sentry` | STM32 et PC : le bouton et la liaison série pilotent le mode (queue) |

## Modes

| Mode | Commande UART | LED | Buzzer | Afficheur |
|---|---|---|---|---|
| Normal | `N` | PB0 clignote (500 ms) | éteint | `n` |
| Alerte | `A` | PB1 clignote (100 ms) | actif | `A` |
| Pause | `P` | PB3 allumée | éteint | `P` |

Les commandes UART concernent la version 2. Le bouton fait défiler Normal, Alerte, Pause.

## Câblage

| Broche | Élément |
|---|---|
| PB0, PB1, PB3 | LED, chacune avec sa résistance |
| PB2 | buzzer actif (via transistor) |
| PC0 à PC6 | segments a à g (cathode commune, une résistance par segment) |
| PC10 | bouton vers GND (pull-up interne) |
| PA2, PA3 | USART2, 115200 bauds, via le ST-LINK |

## Architecture

Quatre tâches : `controle` (priorité 3) décide du mode, `led` (2) pilote les sorties, `journal` (1) annonce les changements, `etat` (1) envoie un rapport toutes les 2 s. Elles communiquent par queues, et un mutex protège l'UART.

## Compiler le STM32

1. Créer un projet STM32CubeIDE pour la NUCLEO-L476RG, avec les en-têtes CMSIS.
2. Ajouter le noyau FreeRTOS (port `GCC/ARM_CM4F`, `heap_4.c`).
3. Copier les fichiers d'un des deux dossiers, puis flasher.

Le code suppose l'horloge par défaut de 4 MHz.

## Lancer la partie PC (Windows)

```
cd v2-smart-sentry
pip install -r requirements.txt
python smart_sentry.py
```

Ajouter sa propre photo `proprietaire.png` dans ce dossier et adapter le port `COM3`. La touche `q` quitte.

La caméra reconnaît le propriétaire (`P`), signale un intrus ou un mouvement (`A`), sinon revient à `N`. Les intrusions sont filmées et journalisées en local.

## Limites et évolutions

- Une photo peut tromper la reconnaissance : ajouter une détection du vivant.
- Le mode peut osciller si le visage est perdu : ajouter une temporisation.
- Le PC ignore les changements faits au bouton : synchroniser les deux.
- Envoyer une notification à distance (ESP32).

```text
[ Webcam PC ] 
      ├──► 1. OpenCV (Haar Cascade) : Détection faciale temps réel
      ├──► 2. DeepFace (SFace)      : Authentification biométrique (Distance < 0.35)
      ├──► 3. OpenCV (absdiff)      : Détection de mouvement (anti-masque / cagoule)
      └──► 4. VideoWriter & Pandas  : Preuve vidéo (.avi) & journal d'audit horodaté (.csv)
                  │
                  ▼ (Liaison série UART @ 115200 bauds via PySerial)
[ STM32L476RG (C Bare-Metal + FreeRTOS) ]
      ├──► ISR USART2 & EXTI10 ──► [ queue_message ] ──► Tâche Contrôle (Priorité 3)
      ├──► [ queue_led ]       ──► Tâche Actionneurs (Priorité 2 : LEDs, Buzzer, 7-Segments)
      └──► [ queue_journal ]   ──► Tâche Télémétrie & Logs (Priorité 1, protégée par Mutex)
