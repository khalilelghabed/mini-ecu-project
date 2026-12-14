# Mini-ECU — Calculateur embarqué automobile à deux nœuds STM32
 
Projet de développement progressif d'un Mini-ECU de régulation de vitesse, avec communication CAN, commande moteur PWM/PID, diagnostic UDS simplifié et validation par tests unitaires, Renode et, à terme, Python/Simulink.
 
**État actuel :** les briques logicielles de base sont développées et validées (PC et simulation Renode). Le fonctionnement à deux STM32 reliés par CAN, la régulation PID/PWM et le diagnostic UDS sont des **objectifs** du projet, pas encore des fonctionnalités validées de bout en bout. Aucun essai n'a encore été fait sur une carte physique : tout est validé sur PC ou en simulation.
 
---
 
## 1. À quoi sert ce projet ?
 
Un ECU (Electronic Control Unit) est un calculateur qui reçoit des informations, exécute une logique de contrôle et agit sur des périphériques ou communique avec d'autres calculateurs. Ce projet reproduit, à une échelle pédagogique, cette chaîne de fonctionnement :
 
1. Acquérir une consigne de vitesse à l'aide d'un potentiomètre (ADC).
2. Transmettre cette consigne sur un réseau CAN depuis un nœud capteur.
3. Recevoir et traiter la consigne dans un nœud de contrôle.
4. Réguler un moteur DC au moyen d'une sortie PWM et d'un correcteur PID, à partir d'une mesure de vitesse (ou d'une grandeur de retour issue d'un modèle de simulation) à définir.
5. Diagnostiquer certaines informations et certains défauts depuis un testeur Python, avec des services UDS simplifiés.
6. Tester séparément les fonctions C, puis leur intégration sur la cible STM32.
Le projet sert à apprendre non seulement à programmer un STM32, mais aussi à organiser, tester et intégrer le logiciel d'un calculateur automobile.
 
---
 
## 2. Architecture cible : deux nœuds STM32 sur CAN
 
```
   Potentiomètre
       │
       ▼
┌───────────────────────┐
│ NŒUD CAPTEUR          │
│ STM32 Nucleo / FDCAN  │
│ ADC → consigne        │
│ Encodage des signaux  │
└───────────┬───────────┘
            │ CAN
            ▼
┌─────────────────────────────┐
│ NŒUD CONTRÔLE               │
│ STM32 Nucleo / FDCAN        │
│ Réception CAN → traitement  │
│ PID → PWM → étage MOSFET    │────► Moteur DC
│ Gestion des défauts         │
└─────────────┬───────────────┘
              ▲
              │ Diagnostic UDS / ISO-TP (à développer)
       Testeur Python (PC)
```
 
- **Version physique (prévue) :** les deux nœuds sont reliés par un bus CAN avec un transceiver par nœud.
- **Version simulée (actuelle) :** les nœuds sont des machines virtuelles Renode reliées par un bus virtuel (`CANHub`), sans transceiver.
Le premier cas d'utilisation visé : le potentiomètre représente la vitesse demandée ; le nœud capteur convertit la tension en consigne, l'encode puis l'envoie par CAN ; le nœud de contrôle décode la consigne, calcule une commande moteur et ajuste le PWM ; le testeur peut ensuite demander des données de fonctionnement ou consulter les défauts.
 
> Ce scénario décrit la finalité du Mini-ECU et non l'état d'avancement actuel.
 
---
 
## 3. Ce qui fonctionne déjà
 
Nous avons commencé par les composants fondamentaux, testables sans réseau CAN ni moteur.
 
| Composant | Fonction dans le futur Mini-ECU | État constaté |
|---|---|---|
| `src/app/signals.c` | Encoder et décoder les signaux de vitesse, consigne, température et états | Développé ; 11 tests unitaires réussis sur PC |
| `src/app/ringbuf.c` | Stocker temporairement des données dans un tampon circulaire (par exemple des messages reçus) | Module développé et testé sur PC ; intégration CAN à venir |

| `src/hal/gpio.c` / `gpio.h` | Configurer et piloter PB0 (LED) et PC13 (bouton) directement par les registres RCC/GPIO | Compilation STM32 réussie, tests unitaires sur PC et scénario Renode validés |

| `main.c` STM32 | Orchestrer la lecture du bouton et le changement d'état de la LED | Compilation ARM et scénario GPIO validés dans Renode |
| `tests/stubs/main.h` | Simuler les éléments de la HAL STM32 pour tester `gpio.c` sur ordinateur | Utilisé pour les tests GPIO |
| `Makefile` | Automatiser la compilation et l'exécution des tests sur PC | Cible `make test_gpio` vérifiée |
 
| `src/hal/clock.c` / `clock.h` | Lire les fréquences système et bus via la HAL RCC | Compilé pour STM32H753ZI ; SYSCLK, HCLK, PCLK1 et PCLK2 vérifiés à 64 MHz dans Renode |

### Validation actuelle dans Renode
 
La plateforme simulée est une **NUCLEO-H753ZI** (STM32H753ZI, Cortex-M7) :
 
- PB0 : LED LD1.
- PC13 : bouton utilisateur.
- Lecture du bouton par polling (lecture régulière de l'entrée).
- Anti-rebond logiciel : temporisation de 30 ms, actuellement dans `main.c` (à extraire dans un module testé sur PC, voir la feuille de route).
| Action | État attendu et observé dans Renode |
|---|---|
| Démarrage | LED OFF (`False`) |
| Premier appui | LED ON (`True`) |
| Relâchement | LED reste ON (`True`) |
| Deuxième appui | LED OFF (`False`) |
 
> Ce test valide l'intégration logicielle GPIO **en simulation**. Il ne valide pas l'anti-rebond sur un bouton physique (un bouton simulé ne rebondit pas), ni la communication CAN.
 
---
 
## 4. Pourquoi ces modules sont utiles ensemble
 
Dans l'application finale, chaque module aura une responsabilité précise :
 
```
ENTRÉES                       TRAITEMENT                     SORTIES
────────                       ──────────                     ───────
Bouton ─► gpio.c ────────────► Logique d'état ──────────────► gpio.c ─► LED
ADC / potentiomètre ─────────► Consigne ─► signals.c ───────► Pilote CAN
Bus CAN ─► pilote CAN ───────► ringbuf.c ─► décodage ───────► PID ─► PWM
Requêtes de diagnostic ──────► ISO-TP / UDS ────────────────► Réponses CAN
```
 
Cette architecture sépare :
 
- **La logique applicative** : décisions, états du calculateur, consignes, PID.
- **Les services réutilisables** : encodage des signaux, tampon circulaire, diagnostic.
- **La couche matérielle (HAL)** : GPIO, ADC, timer, PWM et CAN.
---
 
## 5. Structure du dépôt
 
Certains éléments sont encore prévus (indiqués en commentaire).
 
```
mini-ecu-project/
├── src/
│   ├── app/
│   │   ├── signals.c / signals.h    # Encodage des signaux (existant)
│   │   ├── ringbuf.c / ringbuf.h    # Tampon circulaire (existant)
│   │   └── ...                      # debounce, capteur, PID, logique ECU (prévus)
│   ├── hal/
│   │   ├── gpio.c / gpio.h          # Interface GPIO (existant)
│   │   ├── can_types.h              # Types CAN (existant)
│   │   └── ...                      # ADC, PWM, CAN, UART (prévus)
│   ├── os/                          # Ordonnanceur / FreeRTOS (prévu)
│   └── diag/                        # ISO-TP, UDS, DTC (prévus)
├── tests/
│   ├── test_signals.c
│   ├── test_ringbuf.c
│   ├── test_gpio.c
│   └── stubs/main.h                 # Fausse HAL pour les tests GCC
├── firmware/
│   └── sensor_node/                 # Projet STM32CubeIDE MiniECU_SensorNode_H753 (à ajouter au dépôt, sans Debug/)
├── sim/
│   └── gpio_scenario.resc           # Scénario Renode reproductible (à ajouter)
├── simulink/                        # Modèle moteur / véhicule / PID (prévu)
├── docs/                            # Schémas, messages CAN, exigences, fiche registres
├── build/                           # Fichiers générés (ignorés par Git)
├── Makefile
└── README.md
```
 
Le projet STM32CubeIDE utilisé pour la simulation s'appelle `MiniECU_SensorNode_H753`. Il compile les sources GPIO partagées avec le dépôt grâce à un dossier lié vers `src/hal`.
 
---
 
## 6. Format des données CAN prévu — 8 octets
 
L'encodage défini par `signals.c` représente la charge utile d'un message CAN classique (DLC = 8). Les champs ne constituent pas, à eux seuls, une trame CAN complète sur le bus.
 
| Octet(s) | Information | Encodage | Conversion |
|---|---|---|---|
| 0–1 | Vitesse | `uint16_t` little-endian | Vitesse [km/h] = brut × 0,1 |
| 2–3 | Consigne | `uint16_t` little-endian | Consigne [km/h] = brut × 0,1 |
| 4 | Température | `uint8_t` | Température [°C] = brut − 40 |
| 5, bit 0 | Régulation active | Drapeau 0 ou 1 | 1 = active |
| 5, bit 1 | Défaut | Drapeau 0 ou 1 | 1 = défaut signalé |
| 5, bit 2 | Frein | Drapeau 0 ou 1 | 1 = frein signalé |
| 5, bits 3–7 | Réservés | Bits | Initialisés à 0 |
| 6–7 | Réservés | Octets | Initialisés à 0 |
 
- Les champs `uint16_t` vont théoriquement de 0 à 6553,5 km/h avec cette échelle ; ce n'est pas la plage réaliste d'une voiture.
- La température représentable va de −40 à 215 °C.
- Le little-endian signifie que l'octet de poids faible vient en premier.
- Le DLC = 8 indique huit octets de données, et non huit octets pour l'ensemble de la trame physique CAN.
- L'identifiant CAN, la périodicité d'émission et les règles de traitement des défauts restent à définir dans `docs/`.
---
 
## 7. Règles de codage
 
1. **Pas d'allocation dynamique** (`malloc`, `calloc`, `realloc`, `free`) dans `src/`.
   - Pourquoi : fragmentation du tas, échec d'allocation imprévisible, temps d'exécution non déterministe, interdit ou restreint par MISRA C et ISO 26262.
   - À la place : tableaux statiques de taille fixe, buffers fournis par l'appelant (voir `ringbuf`).
   - Vérification automatique : `make check`.
2. Compilation de `src/` avec `-Wall -Wextra -Werror -std=c11` : zéro avertissement accepté.
3. `volatile` pour les registres matériels et les variables partagées avec une interruption.
4. `const` partout où une donnée n'est pas modifiée ; `static` pour tout ce qui est privé à un fichier.
5. Types à taille fixe (`uint8_t`, `uint16_t`, …) pour tout ce qui est échangé (trames, registres).
---
 
## 8. Comment compiler et tester
 
### Pré-requis sur PC
 
- Ubuntu sous WSL (ou un environnement Linux équivalent).
- GCC et GNU Make.
- Sources du dépôt dans `~/mini-ecu-project`.
### Cibles du Makefile
 
| Commande | Rôle |
|---|---|
| `make` | Compiler les tests |
| `make test` | Exécuter les tests unitaires |
| `make test_gpio` | Compiler et exécuter les tests du module GPIO avec la fausse HAL |
| `make map` | Générer le fichier `.map` (Flash et RAM utilisées) |
| `make check` | Vérifier qu'il n'y a pas d'allocation dynamique dans `src/` |
| `make clean` | Supprimer `build/` |
| `make help` | Afficher l'aide |
 
### Tests unitaires du module GPIO
 
```bash
cd ~/mini-ecu-project
make test_gpio
```
 
Résultat constaté :
 
```
=== TESTS UNITAIRES GPIO ===
 
[TEST] led_write        OK
[TEST] led_toggle       OK
[TEST] button_pressed   OK
 
Tous les tests GPIO ont réussi !
```
 
Principe : sur le PC, `tests/stubs/main.h` remplace les types et constantes matériels fournis habituellement par STM32CubeIDE. Des fonctions HAL simulées vérifient les appels réalisés par `gpio.c`. Cela permet de tester la logique du module sans carte STM32.
 
### Tests unitaires des signaux
 
```bash
make test
```
 
Résultat constaté : 11 tests réussis (initialisation, vitesse, consigne, température, drapeaux, pointeurs invalides et valeurs limites).
 
### Firmware STM32 et simulation Renode
 
Le firmware pour le STM32H753ZI est compilé dans STM32CubeIDE. Les fichiers `src/hal/gpio.c` et `src/hal/gpio.h` sont partagés avec ce projet via un dossier lié. Sur STM32, `gpio.c` utilise la vraie HAL STM32 ; lors des tests PC, il utilise la HAL simulée.
 
Pour refaire le scénario dans Renode, après avoir compilé le firmware et généré le fichier `.elf`, ouvrir le Monitor Renode :
 
```
mach create "miniEcu_test"
machine LoadPlatformDescription @platforms/boards/nucleo_h753zi.repl
sysbus LoadELF @<chemin_du_projet>/Debug/MiniECU_SensorNode_H753.elf
start
sysbus.gpioPortB.GreenLED State
sysbus.gpioPortC.UserButton1 Press
sysbus.gpioPortB.GreenLED State
sysbus.gpioPortC.UserButton1 Release
sysbus.gpioPortB.GreenLED State
sysbus.gpioPortC.UserButton1 Press
sysbus.gpioPortB.GreenLED State
```
 
Remplacer `<chemin_du_projet>` par l'emplacement réel du projet CubeIDE. Laisser Renode exécuter le firmware suffisamment longtemps entre les actions pour dépasser les 30 ms d'anti-rebond. Les valeurs attendues sont `False`, `True`, `True`, `False`.
 
---
 
## 9. Matériel prévu pour la version physique
 
Cette partie est une **prévision** : le projet est actuellement validé uniquement sur PC et en simulation.
 
- 2 cartes STM32 Nucleo compatibles FDCAN (modèles exacts à confirmer ; la NUCLEO-H753ZI est la carte simulée).
- 2 transceivers CAN compatibles avec les niveaux logiques des cartes (CAN-FD si le mode FD est utilisé).
- 2 résistances de terminaison de 120 Ω.
- Potentiomètre pour la consigne de vitesse.
- Moteur DC et circuit de puissance adapté (MOSFET, protection, alimentation dédiée selon les caractéristiques du moteur).
- Dispositif de mesure de vitesse du moteur, ou mesure simulée lors des premières validations du PID.
- Interface CAN adaptée pour le testeur Python.
La validation matérielle des deux nœuds, du moteur et du bus CAN reste à faire. Un transceiver CAN est nécessaire entre un contrôleur FDCAN du microcontrôleur et les lignes physiques CAN_H/CAN_L.
 
---
 
## 10. Feuille de route
 
Le planning initial de huit semaines est conservé comme découpage des travaux, sans présenter les semaines futures comme terminées.
 
| Semaine | Contenu | Avancement |
|---|---|---|
| 1 | Dépôt, structure, bases C, Makefile, règles de codage, GPIO (LED, bouton), anti-rebond | Quasi terminée : anti-rebond à extraire en module testé, tag `semaine-1` à créer |
| 2 | Registres GPIO, horloge, UART, console, débogage | À réaliser (prochaine étape : GPIO par registres) |
| 3 | Interruptions, timers, PWM, ADC | À réaliser |
| 4 | SPI, I2C, DMA, watchdog, FreeRTOS | À réaliser |
| 5 | Communication CAN entre les deux nœuds, fichier DBC | À réaliser |
| 6 | CAN-FD, transport ISO-TP, services UDS, DTC | À réaliser |
| 7 | Modèle Simulink, régulation PID | À réaliser |
| 8 | Architecture inspirée d'AUTOSAR, normes (ISO 26262, ASPICE), tests, documentation, portfolio | À réaliser |
 
Les étapes effectives pourront être réordonnées selon les résultats des tests et le matériel disponible.
 
### Prochaines étapes
 
1. Extraire l'anti-rebond de `main.c` dans `src/app/debounce.c` avec ses tests sur PC, puis créer le tag `semaine-1`.
2. **Jour 7 :** réécrire `src/hal/gpio.c` avec des accès directs aux registres (RCC, MODER, ODR, BSRR), sans HAL, avec une API `gpio_set`, `gpio_clear`, `gpio_toggle`, `gpio_read`. L'interface `mini_ecu_*` ne change pas.
### Intégration prévue ensuite
 
Relier les modules déjà développés : intégrer `signals.c` dans le firmware, inverser un état applicatif `regulation_active` à chaque nouvel appui confirmé, mettre à jour le bit 0 du champ « drapeaux » dans les huit octets de données, et refléter cet état sur la LED. Ce scénario fera passer le projet d'un test GPIO isolé à une petite fonctionnalité intégrée de calculateur.
 
---
 
## 11. Documentation et suivi
 
Pour chaque nouvelle fonction, conserver :
 
- Le besoin et le rôle dans le Mini-ECU.
- L'interface logicielle (`.h`) et son implémentation (`.c`).
- Les commandes de compilation et les tests reproductibles.
- Les résultats réels : PC, simulation ou carte physique.
- Les limites connues et les travaux restant à effectuer.
Les fichiers générés (`build/`, objets `.o`, exécutables de test, `Debug/` de CubeIDE) ne doivent pas être ajoutés par erreur à Git. Les sources, les tests, la documentation et le Makefile sont les éléments à versionner.
 
**Statut global :** bases logicielles et chaîne GPIO validées sur PC et en simulation ; application Mini-ECU à deux nœuds CAN en cours de développement.


### Day 9 — UART Communication and Debug Logging

Implemented UART TX/RX communication on the STM32H753
Sensor Node using USART3 and the STM32 HAL/BSP.

Features:
- UART initialization through BSP COM1
- Byte and text transmission
- Formatted logging using vsnprintf()
- Periodic data output with HAL_GetTick()
- UART reception with circular buffering
- Character echo
- RX buffer overflow counter

Validation:
- TX/RX communication tested in Renode
- Periodic speed and temperature output verified
- RX buffer overflow deliberately triggered
- 18 rejected bytes observed during overflow test
- 15 host-side unit tests passed

Current limitation:
UART reception uses polling. Hardware-level data loss is not
fully monitored, and physical UART communication remains
to be validated.

Technical documentation:
[UART Debug Documentation](docs/uart_debug.md)


### UART Command Console

Implemented a finite state machine (FSM) for UART command parsing.

Supported commands:
- `led on`
- `led off`
- `status`
- `version`

Features:
- WAITING / RECEIVING / DISCARDING states
- Fixed-size command buffer
- Backspace and CR/LF handling
- Unknown command and overflow detection
- GPIO LED control on STM32H753

Validation:
- 11 console unit tests
- UART and GPIO integration validated in Renode

[Technical Documentation](docs/console_uart.md)


##EXTI / NVIC : interruptions externes

### Objectif
Implémenter une détection d'appui sur PC13 par interruption
EXTI13, avec anti-rebond logiciel de 30 ms, afin de remplacer
le polling du bouton.

### Architecture
PC13 → EXTI13 → NVIC → EXTI15_10_IRQHandler()
     → HAL_EXTI_IRQHandler(&H_EXTI_13)
     → Exti_OnInterrupt()
     → Exti_Process()
     → Exti_TakeEmergencyEvent()
     → mini_ecu_led_toggle() → PB0

### Implémentation
- src/hal/exti.c / exti.h : gestion des événements EXTI.
- Callback court signalant l'interruption.
- Machine à états pour validation de l'appui et du relâchement.
- Traitement applicatif hors de l'ISR.
- Intégration à STM32CubeIDE avec STM32 HAL.

### Validation
- Compilation : 0 erreur, 0 warning.
- Simulation : Renode / NUCLEO-H753ZI.
- Console USART3 et commandes LED ON/OFF : OK.
- Premier appui PC13 : OK.
- Relâchement : OK.
- Deuxième appui : OK.
- Maintien sans répétition : OK.

### Limites
- Rebonds courts non caractérisés.
- Validation sur matériel réel à effectuer.
- L'événement d'urgence commande actuellement une LED de test ;
  il ne constitue pas un arrêt d'urgence matériel.

## Timers materiels STM32

Implementation de TIM7 sur STM32L4R5ZI-P :

- Base de temps de 1 ms par interruption.
- Module timer.c / timer.h.
- Module led_blink.c / led_blink.h.
- Clignotement non bloquant de LD2 (PB7) a 2 Hz.
- Verification du callback et du compteur avec SWD.
- Architecture modulaire inspiree d'AUTOSAR Classic.

Documentation : [Jour 14 - TIM7](docs/Jour_14_TIM7.md)



## -- Cooperative Scheduler

### Features
- TIM7 interrupt: 1 ms time base.
- Cooperative scheduler using a task table.
- Task_Read: every 10 ms.
- Task_Status: every 100 ms.
- ECU states: NORMAL and FAULT.
- Fault event generated through B1 / EXTI.
- Modular architecture using App_Init() and App_Process().

### Timing
- Periodic schedule: last_ms += period_ms.
- No blocking HAL_Delay() in scheduler tasks.
- Task execution time target: less than 1 ms.

### Validation
- STM32L4 firmware builds successfully.
- UART, LEDs and button tested.
- NORMAL-to-FAULT transition tested.
- 10 ms and 100 ms scheduling observed on hardware.
- PC unit tests postponed.

### Documentation
See docs/Jour_15_Scheduler.md.

##  ADC: Potentiometer Acquisition


### Objective
Acquire an analog signal from a potentiometer using
ADC1 on the STM32 NUCLEO-L4R5ZI-P and convert it
into a PWM motor command.

### Hardware Configuration

| Parameter | Configuration |
|---|---|
| Board | NUCLEO-L4R5ZI-P |
| ADC | ADC1 |
| Channel | ADC1_IN1 |
| Input pin | PC0 (A1) |
| Resolution | 12 bits |
| Input range | 0 to 3.3 V |
| Sampling time | 47.5 ADC cycles |
| Trigger | Software |
| Acquisition | Polling |

### Software Architecture

Potentiometer
    |
    v
ADC1 (PC0)
    |
    v
adc.c / adc.h
    |
    v
Task_Read() - 10 ms
    |
    v
MotorControl_SetTarget()
    |
    v
motor_control.c
    |
    v
pwm.c - TIM15 CH1
    |
    v
DC Motor

### Main Features

- ADC calibration during initialization.
- 12-bit analog-to-digital conversion.
- Periodic ADC reading every 10 ms.
- ADC values mapped to 0-30% target PWM duty.
- Integration with the existing motor-control ramp.
- Modular implementation without application
  logic inside main.c.

### Validation Results

| Test | Result |
|---|---|
| ADC calibration | PASS |
| Minimum ADC reading | 353-355 |
| Maximum ADC reading | 4089-4095 |
| Potentiometer variation | PASS |
| Real motor controlled through PWM | PASS |

### Limitations

- PWM duty is a motor command, not an RPM measurement.
- Moving-average filtering is not yet implemented.
- Python plotting from UART data is pending.
- The dedicated sensor.c module was not retained
  for this simple ADC-to-motor implementation.

### Documentation

[ADC and Potentiometer](docs/ADC_Potentiometer.md)

---

##  SPI: ADXL345 Accelerometer

### Objective

Implement SPI communication between the STM32
NUCLEO-L4R5ZI-P and an ADXL345 accelerometer.

Read the sensor identification register, configure
its operating mode, and acquire acceleration data.

### SPI Configuration

| Parameter | Configuration |
|---|---|
| Peripheral | SPI1 |
| Mode | Full-Duplex Master |
| CPOL | High |
| CPHA | 2 Edge |
| SPI Mode | Mode 3 |
| Data Size | 8 bits |
| First Bit | MSB First |
| NSS | Software |
| CS pin | PD14 |

### Hardware Connections

| ADXL345 | STM32 |
|---|---|
| VCC | 3.3V |
| GND | GND |
| SCL | PA5 - SPI1_SCK |
| SDA | PA7 - SPI1_MOSI |
| SDO | PA6 - SPI1_MISO |
| CS | PD14 - GPIO Output |

### Software Architecture

ecu_app.c
    |
    v
adxl345.c / adxl345.h
    |
    v
spi.c / spi.h
    |
    v
SPI1 Peripheral
    |
    v
ADXL345

### Main Features

- Full-duplex SPI communication.
- Software Chip Select control.
- Register read and write operations.
- ADXL345 identification verification.
- Measurement mode configuration.
- Multibyte acquisition of X, Y and Z.
- UART display of acceleration in mg.

### Sensor Configuration

| Register | Address | Value |
|---|---|---|
| DEVID | 0x00 | 0xE5 |
| POWER_CTL | 0x2D | 0x08 |
| DATA_FORMAT | 0x31 | 0x08 |

The X/Y/Z acceleration data is read from
registers 0x32 to 0x37.

### Validation Results

| Test | Result |
|---|---|
| SPI communication | PASS |
| DEVID = 0xE5 | PASS |
| ADXL345 identification | PASS |
| X/Y/Z data acquisition | PASS |
| UART display | PASS |
| Stationary measurements | PASS |
| Controlled 90-degree tilt | Pending |
| Logic analyzer capture | Pending |

Example of measured data:

    [SPI] DEVID = 0xE5
    [SPI] ADXL345 detected!

    [ADXL345] X=3 mg | Y=218 mg | Z=951 mg

The sensor measures acceleration along three axes.
Stationary readings also contain the effect of gravity.

### Documentation

[SPI and ADXL345](docs/SPI_ADXL345.md)

---

## Hardware Validation Summary

| Functionality | Status |
|---|---|
| ADC1 acquisition | Validated |
| Potentiometer-controlled motor PWM | Validated |
| SPI1 communication | Validated |
| ADXL345 identification | Validated |
| Acceleration X/Y/Z acquisition | Validated |

The ADC and SPI tests above were carried out on the
physical STM32 NUCLEO-L4R5ZI-P board.

## ADC Acquisition with Circular DMA

The Mini-ECU supports timer-triggered analog acquisition
using ADC1 and DMA in Circular mode.

### Features

- 12-bit ADC acquisition on PC0 (ADC1_IN1)
- Automatic conversion triggering using TIM2
- Acquisition frequency: 100 Hz
- Peripheral-to-Memory DMA transfers
- Circular single-sample buffer
- Non-blocking ADC sample reading
- LED control using an ADC threshold
- UART monitoring of ADC measurements
- CPU cycle measurement using DWT

### Hardware Validation

The feature was successfully tested on the
STM32 NUCLEO-L4R5ZI-P.

The LED turns ON when the ADC value reaches 2048
and turns OFF below this threshold.

The measured execution time for retrieving the
latest DMA sample through the sensor interface
was 144 CPU cycles (9 us at 16 MHz).

This is a software-read measurement, not a complete
CPU utilization benchmark against polling.

### Documentation

See [ADC Circular DMA Documentation](docs/ADC_DMA.md)
for configuration, architecture, implementation
and experimental results.

---

## FreeRTOS — Real-Time Task Scheduling

The Mini-ECU integrates FreeRTOS using CMSIS-RTOS V2
on the STM32L4R5ZI microcontroller.

The application was migrated from a cooperative
scheduler to a preemptive task-based architecture.

### Application Tasks

| Task | Priority | Target Period | Function |
|------|----------|---------------|----------|
| SensorTask | High | 10 ms | ADC/DMA sensor acquisition |
| ControlTask | AboveNormal | 20 ms | LED control based on ADC |
| ConsoleTask | Normal | 5 ms | UART commands and diagnostics |

### Main Features

- Preemptive task scheduling.
- 1 ms FreeRTOS system tick.
- Static allocation of application tasks.
- Periodic scheduling using osDelayUntil().
- Integration with existing embedded drivers.
- ADC acquisition using TIM2 and circular DMA.
- Task monitoring through STM32CubeIDE Debug.

### Hardware Validation

The application was flashed and tested on the
STM32 NUCLEO-L4R5ZI development board.

The potentiometer successfully controls the LED
through the ADC/DMA and FreeRTOS application tasks.

Task states and priorities were observed using
the STM32CubeIDE FreeRTOS debugger.

Additional timing and synchronisation validation
remains to be completed.

### Technical Documentation

See [FreeRTOS Integration](docs/FREERTOS.md)
for the architecture, configuration, implementation,
hardware validation and remaining improvements.
