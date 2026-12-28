# Cartographie mémoire de l'examen

Les adresses exactes du noyau dépendent de la compilation ; elles sont affichées au démarrage.

| Zone | Adresse physique | Adresse virtuelle | T1 | T2 |
|-|-|-|-|-|
| Noyau, PGD/PTB, piles noyau | `0x000000 - 0x3fffff` | identique | ring 0 | ring 0 |
| Code `user1`, `user2`, `sys_counter` | `0x400000` | identique | lecture | lecture |
| Pile utilisateur T1 (4 Ko) | `0x401000` | identique | lecture/écriture | non mappée |
| Pile utilisateur T2 (4 Ko) | `0x402000` | identique | non mappée | lecture/écriture |
| Page partagée (4 Ko) | `shared_page` (dans le noyau) | T1 : `0x7fe000`, T2 : `0x7ff000` | lecture/écriture | lecture/écriture |

* Chaque tâche a son PGD et ses 2 PTB : la première pour le noyau, la seconde pour l'espace utilisateur (`0x400000 - 0x7fffff`).
* Chaque tâche a sa pile noyau de 4 Ko. `tss.s0.esp` est mis à jour à chaque changement de tâche.
* La section `.user` est placée à 4 Mo par `utils/linker.lds`, soit une entrée de PGD distincte de celle du noyau.
* L'appel système `0x80` vérifie dans les tables de pages que le pointeur reçu est accessible au ring 3 avant de le lire.
