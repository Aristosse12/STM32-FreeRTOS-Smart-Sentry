# Smart Sentry : surveillance avec STM32, FreeRTOS et vision par ordinateur

Ce projet est un système de contrôle d'accès et de détection d'intrusion. Il associe une carte STM32L476RG programmée en C Bare-Metal sous FreeRTOS à un script Python (OpenCV et DeepFace) qui analyse le flux vidéo d'une webcam.

![image_cablage](images/image2.jpg)

## Organisation du dépôt

• `v1-stm32-autonome` : la première version où le STM32 tourne seul et change d'état uniquement via le bouton poussoir (synchronisation par sémaphore binaire).  
• `v2-smart-sentry` : le système complet qui relie le microcontrôleur au PC via l'UART (les ordres du bouton et de la liaison série passent par une même queue).

## Fonctionnement et modes

• `Mode Normal`(`N`) : la LED verte sur `PB0` clignote toutes les 500 ms, le buzzer est coupé et l'afficheur indique `n`.   
• `Mode Alerte` (`A`): la LED rouge sur `PB1` clignote rapidement toutes les 100 ms, le buzzer actif sur PB2 sonne et l'afficheur indique `A`.  
• `Mode Pause` (`P`) : la LED bleue sur `PB3` reste allumée fixe, le buzzer est coupé et l'afficheur indique `P`.  

Le système gère trois états. En `version 1`, un appui sur le bouton fait défiler les modes dans l'ordre. [Vidéo du test](images/video1.mp4)

En `version 2`, le PC pilote les modes par liaison série, tandis que le bouton physique agit comme un arrêt prioritaire : un premier appui coupe l'alarme et force le mode Pause (en bloquant les commandes du PC), et un second appui réarme la surveillance en mode Normal. [Vidéo du test](images/video2.mp4)

## Câblage sur la NUCLEO-L476RG

• `PB0`, `PB1`, `PB3` : les trois `LED` d'état (verte, rouge, bleue), chacune en série avec sa résistance.  
• `PB2` : commande de la base d'un transistor NPN (via une résistance de 1 kΩ) pour alimenter le buzzer actif.  
• `PC0` à `PC6` : segments a à g de l'afficheur 7 segments (cathode commune 5011AS, avec une résistance par segment).  
• `PC10` : bouton poussoir relié au GND (résistance de pull-up interne activée).  
• `PA2`, `PA3` : liaison série USART2 configurée à 115200 bauds, reliée au PC via le ST-LINK.  

## Architecture logicielle (FreeRTOS)

Le firmware s'appuie sur quatre tâches qui communiquent sans variables partagées risquées :

1. `controle` (priorité 3) : reçoit les événements depuis les interruptions (bouton `EXTI10` et réception `USART2`) via une queue et met à jour le mode courant.
2. `led` (priorité 2) : pilote les LED, le buzzer et l'afficheur 7 segments en fonction des ordres reçus dans sa queue.
3. `journal` (priorité 1) : envoie un message sur l'UART à chaque changement d'état.
4. `etat` (priorité 1) : envoie un rapport périodique toutes les 2 secondes.
   
Un mutex protège l'accès à `USART2` pour éviter que les messages des tâches `journal` et `etat` ne se mélangent.

## Compiler la partie STM32

1. Créer un projet vide dans STM32CubeIDE pour la NUCLEO-L476RG en incluant les en-têtes CMSIS.
2. Ajouter les fichiers sources du noyau FreeRTOS (port `GCC/ARM_CM4F` et gestion mémoire `heap_4.c`).
3. Copier les fichiers sources d'un des deux dossiers (`v1` ou `v2`), compiler et flasher la carte.
   
Note : le registre `BRR` de l'UART est calculé pour l'horloge MSI par défaut de 4 MHz.

## Lancer la partie PC (Windows)

Placer une photo recadrée du visage autorisé nommée `proprietaire.png` dans le dossier `v2-smart-sentry`, adapter le numéro de port (`COM3`) dans le script si besoin, puis lancer :

```
cd v2-smart-sentry
pip install -r requirements.txt
python smart_sentry.py
```

Une temporisation de 3 secondes maintient l'état actif (`P` ou `A`) en cas de perte brève du visage avant de repasser en mode Normal (`N`) et un compteur exige 5 images consécutives avant de déclencher une alerte pour éviter les faux déclenchements (clignement des yeux).

La caméra détecte les visages avec Haar Cascade et vérifie l'identité avec le modèle SFace de DeepFace : si le propriétaire est reconnu, le système passe en Pause (`P`). Si un inconnu est détecté ou qu'un mouvement important est repéré sans visage (cas d'un intrus masqué), le système passe en Alerte (`A`), filme la scène dans `smart_sentry.avi` et enregistre l'événement dans `journal_securite.csv`. Appuyer sur `q` permet de quitter proprement.

![journal_securite](images/journal.jpg)

## Limites et évolutions possibles

• Une photo présentée devant la caméra peut tromper la reconnaissance : ajouter une détection du vivant (clignement des yeux).   
• Ajouter un module ESP32 pour envoyer des notifications d'alerte à distance.
