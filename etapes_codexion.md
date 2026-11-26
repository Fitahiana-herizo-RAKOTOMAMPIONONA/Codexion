# Guide d'Implémentation pour Codexion

Ce document détaille les étapes méthodologiques et techniques pour concevoir et implémenter le projet **Codexion** conformément au sujet.

---

## 📋 Phase 1 : Conception des Structures de Données

Afin de modéliser proprement la simulation, il convient de définir les structures suivantes dans vos fichiers d'en-tête (headers) :

### 1. Structure de Requête de Dongle (`t_request`)
Cette structure représentera une demande d'acquisition d'un dongle par un codeur dans la file d'attente (le tas).
```c
typedef struct s_request
{
    int     coder_id;       // ID du codeur (1 à N)
    long    priority;       // Priorité : timestamp d'arrivée (FIFO) ou date limite d'épuisement (EDF)
    long    arrival_time;   // Timestamp de la demande (sert de tie-breaker en cas d'égalité en EDF)
} t_request;
```

### 2. Structure de File de Priorité (`t_heap`)
Chaque dongle aura sa propre file d'attente sous forme de Min-Heap (tas binaire).
```c
typedef struct s_heap
{
    t_request   *requests;  // Tableau dynamique de requêtes
    int         size;       // Nombre actuel d'éléments
    int         capacity;   // Capacité maximale (nombre de codeurs)
} t_heap;
```

### 3. Structure de Dongle (`t_dongle`)
Gère l'état individuel de chaque dongle physique présent sur la table.
```c
typedef struct s_dongle
{
    int             id;             // Identifiant du dongle (1 à N)
    int             available;      // 1 si disponible, 0 si pris
    long            available_at;   // Timestamp (ms) après lequel le dongle redevient utilisable (cooldown)
    t_heap          heap;           // File de priorité pour ce dongle
    pthread_mutex_t mutex;          // Protège l'état de ce dongle et son tas
    pthread_cond_t  cond;           // Utilisée pour faire patienter les codeurs
} t_dongle;
```

### 4. Structure de Codeur (`t_coder`)
Gère l'état et le cycle de vie de chaque thread codeur.
```c
typedef struct s_coder
{
    int             id;                 // Identifiant du codeur (1 à N)
    int             compile_count;      // Nombre de compilations effectuées
    long            last_compile_start; // Timestamp ms du début de la dernière compilation
    int             left_dongle_id;     // ID du dongle à sa gauche
    int             right_dongle_id;    // ID du dongle à sa droite
    pthread_t       thread;             // Thread POSIX du codeur
    pthread_mutex_t state_mutex;        // Protège l'accès à last_compile_start et compile_count par le moniteur
    struct s_env    *env;               // Pointeur vers l'environnement global
} t_coder;
```

### 5. Structure d'Environnement Global (`t_env`)
Contient l'état global et partagé de la simulation pour éviter l'usage de variables globales.
```c
typedef struct s_env
{
    t_flag          flags;              // Arguments de la ligne de commande
    t_coder         *coders;            // Tableau dynamique des codeurs
    t_dongle        *dongles;           // Tableau dynamique des dongles
    long            start_time;         // Temps de début de la simulation
    int             simulation_active;  // Indicateur d'activité (0 pour arrêter)
    pthread_mutex_t active_mutex;       // Protège simulation_active
    pthread_mutex_t write_mutex;        // Protège la sortie standard (logs sérialisés)
} t_env;
```

---

## 🛠️ Phase 2 : Implémentation du Tas Binaire (Min-Heap)

Puisqu'il n'y a pas de file de priorité standard en C, vous devez implémenter les opérations classiques sur un tas binaire :
1. **`init_heap` / `free_heap`** : Allouer et libérer le tableau interne.
2. **`insert_heap`** : Insérer une requête et réorganiser vers le haut (*up-heap* / *bubble-up*).
3. **`pop_heap`** : Extraire l'élément prioritaire (racine) et réorganiser vers le bas (*down-heap* / *heapify*).
4. **`peek_heap`** : Lire la requête prioritaire sans l'extraire.
5. **`remove_by_coder_id`** : Utile pour retirer une requête en cours si un codeur subit un burnout avant d'avoir obtenu le dongle.
6. **Fonction de comparaison (`compare_requests`)** :
   - Si `priority` A < B : A est prioritaire.
   - Si `priority` A == B : Utiliser `arrival_time` (celui arrivé en premier est prioritaire).

---

## ⏱️ Phase 3 : Gestion du Temps et Logs Sérialisés

1. **Calcul du temps** :
   - Implémenter une fonction `get_time_in_ms()` utilisant `gettimeofday()` pour retourner le temps actuel en millisecondes.
2. **Sérialisation des logs** :
   - Implémenter une fonction d'affichage sécurisée `print_log(t_env *env, int coder_id, const char *msg)` :
     - Verrouiller `env->write_mutex`.
     - Si `env->simulation_active` est toujours vrai, afficher le message sous la forme : `[timestamp_relatif] [coder_id] [message]`.
     - Déverrouiller `env->write_mutex`.

---

## 🔄 Phase 4 : Algorithme d'Acquisition et Libération des Dongles

C'est l'étape la plus critique pour éviter les **deadlocks** et garantir l'arbitrage (FIFO/EDF).

### 1. Prévention des Deadlocks (Ordre Strict)
Pour éviter qu'un cycle d'attente circulaire ne se crée (ex: codeur 1 prend dongle 1 et attend dongle 2, tandis que codeur 2 prend dongle 2 et attend dongle 1), vous devez **toujours verrouiller/demander les dongles dans le même ordre d'index (du plus petit ID au plus grand ID)**.
- Exemple : Le codeur a besoin de `left_dongle_id` et `right_dongle_id`.
- Déterminer `first_dongle` = `min(left, right)` et `second_dongle` = `max(left, right)`.
- Demander `first_dongle`, puis `second_dongle`.

### 2. Logique d'attente et d'arbitrage dans un dongle
Pour acquérir un dongle :
1. Verrouiller le mutex du dongle.
2. Insérer une requête dans le tas du dongle (`t_request`) :
   - Si le scheduler est **FIFO** : la priorité est le timestamp actuel de la requête.
   - Si le scheduler est **EDF** : la priorité est la date limite du codeur (`last_compile_start + time_to_burnout`).
3. Entrer dans une boucle d'attente :
   - Récupérer le temps actuel `now`.
   - **Condition de réussite** : Le codeur est au sommet du tas du dongle (`peek_heap`) **ET** le dongle est libre (`available == 1`) **ET** le cooldown est expiré (`now >= available_at`).
   - Si la condition est remplie :
     - Retirer la requête du tas (`pop_heap`).
     - Marquer `available = 0`.
     - Sortir de la boucle d'attente.
   - Si la condition n'est pas remplie :
     - Si le dongle est libre mais le cooldown n'est pas expiré (`now < available_at`), attendre via `pthread_cond_timedwait(&dongle->cond, &dongle->mutex, &timeout)` où `timeout` correspond à `available_at`.
     - Sinon, attendre indéfiniment via `pthread_cond_wait(&dongle->cond, &dongle->mutex)`.
4. Déverrouiller le mutex du dongle.
5. Imprimer le log : `[timestamp] [X] has taken a dongle`.

### 3. Libération d'un dongle
Après la compilation :
1. Verrouiller le mutex du dongle.
2. Définir `available = 1`.
3. Calculer `available_at = get_time_in_ms() + dongle_cooldown`.
4. Réveiller tous les threads en attente sur ce dongle avec `pthread_cond_broadcast(&dongle->cond)`.
5. Déverrouiller le mutex du dongle.

---

## 🚦 Phase 5 : Cycle de Vie d'un Codeur

Chaque thread codeur exécute la routine suivante dans une boucle `while (simulation_active)` :
1. **Acquérir** le premier dongle (le plus petit ID des deux).
2. **Acquérir** le second dongle (le plus grand ID).
3. **Compiler** :
   - Verrouiller le mutex d'état du codeur.
   - Enregistrer `last_compile_start = get_time_in_ms()`.
   - Déverrouiller le mutex d'état.
   - Imprimer `X is compiling`.
   - Attendre pendant `time_to_compile` (avec `usleep`).
4. **Libérer** les deux dongles.
5. Verrouiller le mutex d'état pour incrémenter `compile_count`.
6. **Déboguer** :
   - Imprimer `X is debugging`.
   - Attendre pendant `time_to_debug`.
7. **Refactoriser** :
   - Imprimer `X is refactoring`.
   - Attendre pendant `time_to_refactor`.

---

## 🕵️ Phase 6 : Détection de Burnout (Le Moniteur)

Le moniteur s'exécute dans un thread dédié pour surveiller et arrêter la simulation :
1. Parcourir en boucle tous les codeurs.
2. Pour chaque codeur (en verrouillant son `state_mutex`) :
   - Calculer le temps écoulé depuis sa dernière compilation : `elapsed = get_time_in_ms() - last_compile_start`.
   - Si `elapsed >= time_to_burnout` :
     - Verrouiller `env->write_mutex`.
     - Si la simulation est active, marquer `env->simulation_active = 0` et imprimer **immédiatement** (dans les 10 ms maximum) : `[timestamp] [X] burned out`.
     - Déverrouiller `env->write_mutex`.
     - Réveiller tous les threads en attente (via broadcast sur toutes les variables de condition des dongles) pour forcer leur arrêt propre.
     - Sortir de la boucle de monitoring et quitter le thread.
3. Vérifier également si tous les codeurs ont atteint le nombre de compilations requis (`number_of_compiles_required`) :
   - Si oui, basculer `env->simulation_active = 0`, réveiller les threads et terminer proprement.
4. Pour éviter de consommer 100% du CPU tout en restant sous la limite des 10 ms pour le log de burnout, effectuer des pauses contrôlées (ex: `usleep(1000)`) entre chaque passage de vérification.

---

## 🧹 Phase 7 : Nettoyage et Libération des Ressources

À la fin de la fonction `main` :
1. Attendre la fin de tous les threads codeurs et du thread moniteur avec `pthread_join`.
2. Parcourir et détruire tous les mutex et variables de condition créés :
   - Mutexes et variables de condition de chaque dongle.
   - Mutexes d'état de chaque codeur.
   - Mutexes globaux (`write_mutex`, `active_mutex`).
3. Libérer toutes les zones de mémoire dynamique allouées avec `free()` (les structures de codeurs, de dongles, ainsi que les tableaux internes des tas).

---

## 📝 Phase 8 : Rédaction du README.md

Conformément à la charte du projet, votre `README.md` doit contenir :
- Une phrase d'italique en première ligne : *This project has been created as part of the 42 curriculum by &lt;votre_login&gt;*.
- Une section **Description** (présentation globale).
- Une section **Instructions** (compilation via le Makefile, arguments, exécution).
- Une section **Resources** (références de synchronisation, et une explication claire de l'usage de l'IA).
- Une section **Blocking cases handled** (détail de la prévention des deadlocks, starvation, cooldown, détection du burnout < 10ms, sérialisation des logs).
- Une section **Thread synchronization mechanisms** (explication de l'utilisation de `pthread_mutex_t`, `pthread_cond_t` et de votre arbitrage de tas).

















# 🔍 Audit Complet — Codexion v1.5

> Audit réalisé le 26/11/2026 — **aucun code modifié**, analyse en lecture seule.

---

## Résumé exécutif

| Catégorie | Statut |
|---|---|
| Compilation `-Wall -Wextra -Werror -pthread` | ✅ 0 warning |
| Variables globales | ✅ Aucune |
| ThreadSanitizer (data races) | ✅ Aucune race détectée |
| AddressSanitizer (segfault, heap overflow) | ✅ Aucun crash |
| Relink inutile Makefile | ✅ Pas de relink |
| Parsing entrées invalides | ✅ Rejets corrects |
| Tests fonctionnels (2–5 coders) | ⚠️ Fonctionne mais problèmes logiques |

---

## 🔴 Bugs Critiques (bloquants en évaluation)

### 1. Fonctions interdites : `nanosleep` et `atol`

> [!CAUTION]
> Le sujet liste explicitement les fonctions autorisées. `nanosleep` et `atol` n'en font **pas** partie.

| Fichier | Ligne | Fonction interdite |
|---|---|---|
| [time.c](file:///Users/herizora/Development/42/Codexion/coders/utils/time.c#L37) | 37 | `nanosleep()` dans `precise_sleep()` |
| [parsing_flag.c](file:///Users/herizora/Development/42/Codexion/coders/parsing/parsing_flag.c#L58) | 58 | `atol()` dans `parse_long()` |

**Impact** : Note 0 automatique si détecté par le correcteur.

**Correction** :
- Remplacer `nanosleep` par `usleep()` (autorisé)
- Remplacer `atol` par `atoi()` (autorisé), ou parser manuellement en `long`

---

### 2. Nom du programme incorrect : `codexion.out` au lieu de `codexion`

> [!CAUTION]
> Le sujet exige `Program Name: codexion`. Le Makefile produit `codexion.out`.

Fichier : [Makefile](file:///Users/herizora/Development/42/Codexion/Makefile#L5) — `NAME = codexion.out`

**Impact** : Échec des tests automatiques et de l'évaluation.

---

### 3. Cas 1 coder : devrait burnout, mais compile normalement

> [!CAUTION]
> Le sujet dit : « If there is only one coder, there should be only one dongle on the table. » Avec 1 seul dongle, le coder ne peut pas compiler (il faut 2 dongles). Il devrait **toujours** burnout.

**Résultat observé** avec `./codexion.out 1 800 200 200 200 3 50 fifo` :
```
0 1 has taken a dongle
0 1 has taken a dongle     ← prend le MÊME dongle 2 fois !
0 1 is compiling           ← compile avec succès — INCORRECT
```

**Cause** : Dans [dongle.c:24-25](file:///Users/herizora/Development/42/Codexion/coders/dongle/dongle.c#L24-L25), avec `count = 1` :
```c
sim->coders[0].left  = &sim->dongles[(0 + 1 - 1) % 1];  // = dongles[0]
sim->coders[0].right = &sim->dongles[0];                 // = dongles[0]
```
`left` et `right` pointent vers le **même dongle**. Le coder "prend" le même dongle 2 fois.

**Correction** : Détecter le cas `number_of_coders == 1` et forcer le burnout (ou ne pas assigner 2 pointeurs vers le même dongle).

---

### 4. Mutex/Cond des dongles : jamais initialisés, jamais détruits

> [!WARNING]
> La structure `t_dongle` contient `pthread_mutex_t mutex` et `pthread_cond_t cond`, mais ces champs ne sont **jamais initialisés** (`pthread_mutex_init` / `pthread_cond_init`) ni détruits.

Fichier : [dongle.c](file:///Users/herizora/Development/42/Codexion/coders/dongle/dongle.c#L30-L44) — `init_dongle()` n'appelle ni `pthread_mutex_init` ni `pthread_cond_init`.

Le code fonctionne uniquement parce que `ft_calloc` met la mémoire à zéro et que ces champs ne sont pas utilisés directement (le scheduler utilise `scheduler_mutex` global). Mais c'est un code mort / une incohérence d'architecture.

---

### 5. Mutexes de simulation : jamais détruits en fin normale

> [!WARNING]
> `init_simulation_sync()` initialise `print_mutex`, `state_mutex`, `scheduler_mutex`, `scheduler_cond` et `sleep_cond`. Mais **aucune fonction ne les détruit** à la fin de la simulation dans le chemin normal (pas d'erreur).

Les `pthread_mutex_destroy` / `pthread_cond_destroy` dans [simulation.c](file:///Users/herizora/Development/42/Codexion/coders/simulation/simulation.c#L15-L39) ne sont appelés que dans les **chemins d'erreur** de `init_simulation_sync`.

De même, les coder mutexes/conds créés dans `init_coders()` ne sont jamais détruits en fin normale. `destroy_coders_mutexes()` n'est appelé que dans le chemin d'erreur de `init_coders`.

**Impact** : Fuite de ressources système. Peut déclencher un rapport de fuite Valgrind.

---

### 6. `free_coders_dongles` ne libère rien d'autre que la mémoire heap

Fichier : [init_coders.c:99-104](file:///Users/herizora/Development/42/Codexion/coders/coders/init_coders.c#L99-L104)

```c
void free_coders_dongles(t_simulation *sim)
{
    free_requests(&sim->heap.queue);
    free(sim->coders);
    free(sim->dongles);
}
```

Manque :
- `destroy_coders_mutexes(sim, sim->flag.number_of_coders)` pour les mutex/cond des coders
- Destruction de `print_mutex`, `state_mutex`, `scheduler_mutex`, `scheduler_cond`, `sleep_cond`

---

## 🟠 Problèmes Moyens

### 7. `take_dongles()` : logique inversée et return value ignorée

Dans [action_coders.c:15-29](file:///Users/herizora/Development/42/Codexion/coders/coders/action_coders.c#L15-L29), `take_dongles` appelle `can_take_dongles()` mais :

1. **Return value ignorée** dans [init_coders.c:82](file:///Users/herizora/Development/42/Codexion/coders/coders/init_coders.c#L82) : `take_dongles(sim, coder, get_current_time());` — le retour n'est pas vérifié.
2. **Logique potentiellement inversée** : `can_take_dongles` retourne 1 si les 2 dongles sont libres ET les cooldowns sont passés, mais dans `take_dongles`, si `can_take_dongles` retourne vrai (1), on… quitte avec return 0 ? C'est déroutant. En fait, `can_take_dongles` semble retourner 1 quand on **peut** prendre les dongles, mais `take_dongles` fait `if (can_take_dongles(...)) return 0;` — cela suggère "si on peut prendre, ne rien faire et retourner 0 (erreur)".

La logique fonctionne en pratique parce que le scheduler a déjà attribué les dongles, mais le code est incohérent.

### 8. `take_dongles` refait `available = 1` alors que le scheduler l'a déjà fait

Le scheduler dans [scheduler.c:70-74](file:///Users/herizora/Development/42/Codexion/coders/scheduler/scheduler.c#L70-L74) met `coder->left->available = 1` et `coder->right->available = 1`. Puis `take_dongles` le refait dans [action_coders.c:23-24](file:///Users/herizora/Development/42/Codexion/coders/coders/action_coders.c#L23-L24). C'est redondant.

### 9. `print_format` ne vérifie pas le flag `stop`

[ft_print_format.c](file:///Users/herizora/Development/42/Codexion/coders/utils/ft_print_format.c#L15-L32) — La fonction `print_format` n'est pas gardée par une vérification de `sim->stop`. Des messages d'état (prise de dongle, compilation, etc.) **peuvent être imprimés après le burnout** d'un autre coder.

Le sujet dit : « A displayed state message should not be mixed up with another message ». Des messages post-burnout risquent d'être considérés comme invalides.

### 10. `dongle_cooldown` est un `int` au lieu de `long`

Dans [codexion.h:55](file:///Users/herizora/Development/42/Codexion/coders/header/codexion.h#L55) : `int dongle_cooldown;`

Tous les autres temps (`time_to_burnout`, `time_to_compile`, etc.) sont des `long`. Le cooldown devrait l'être aussi pour cohérence et pour éviter un overflow avec de grandes valeurs.

### 11. `parse_int_zero` : dead code / logique inutile

[parsing_flag.c:44-52](file:///Users/herizora/Development/42/Codexion/coders/parsing/parsing_flag.c#L44-L52) :

```c
static int parse_int_zero(char *str, int *value)
{
    if (!is_number(str))
        return (0);
    *value = atoi(str);
    if (*value < 0)
        return (0);
    return (1);
}
```

`is_number` ne laisse passer que des chiffres `[0-9]`, donc `atoi` ne retournera **jamais** une valeur négative. Le test `*value < 0` est du code mort.

### 12. Overflow integer non détecté

`is_number()` vérifie que les caractères sont `[0-9]` mais ne vérifie pas la longueur. `atoi("99999999999999999")` cause un **overflow integer silencieux** (comportement indéfini en C). Le test avec cette valeur **bloque** le programme (tentative de créer des milliards de coders).

---

## 🟡 Problèmes Mineurs

### 13. `ft_str_tolower` modifie `argv` en place

[parsing_flag.c:79-81](file:///Users/herizora/Development/42/Codexion/coders/parsing/parsing_flag.c#L79-L81) : `ft_str_tolower(argv[8])` modifie directement la chaîne `argv[8]`. Sur certaines plateformes/compilateurs, `argv` peut être en mémoire read-only. C'est un **comportement indéfini** potentiel.

### 14. Erreur dans `init_simulation_sync` : `pthread_cond_destroy` appelé sur un cond non initialisé

[simulation.c:32](file:///Users/herizora/Development/42/Codexion/coders/simulation/simulation.c#L32) : Si `pthread_cond_init(&sim->scheduler_cond)` **échoue**, le code fait `pthread_cond_destroy(&sim->scheduler_cond)` — destruction d'un cond qui n'a pas été initialisé avec succès. C'est un UB potentiel.

### 15. `calloc.c` a un double header 42

[calloc.c](file:///Users/herizora/Development/42/Codexion/coders/utils/calloc.c#L1-L23) contient deux blocs de commentaire « 42 header » consécutifs. Le Norminette pourrait le signaler.

### 16. `utils.h` : pas de newline en fin de fichier

[utils.h](file:///Users/herizora/Development/42/Codexion/coders/utils/utils.h) — Le fichier se termine sans `\n`. La norme POSIX et certains compilateurs le signalent.

### 17. `utils.h` ↔ `codexion.h` : inclusion circulaire

`utils.h` inclut `../header/codexion.h`, et `codexion.h` inclut `../utils/utils.h`. C'est une **inclusion circulaire** protégée par les guards `#ifndef`, mais c'est une mauvaise pratique. Un seul header principal devrait suffire.

### 18. Makefile : `DIRECTORY ?= .` non utilisé

[Makefile:18](file:///Users/herizora/Development/42/Codexion/Makefile#L18) — Variable `DIRECTORY` définie mais jamais utilisée.

### 19. Makefile : pas de règle `bonus`

Le sujet exige une règle `bonus` dans le Makefile. Elle est absente. (Note: le sujet dit « if applicable for bonuses », mais `.PHONY` liste `bonus` comme cible, qui n'existe pas, ce qui peut causer un problème.)

### 20. `monitor_routine` utilise `precise_sleep(1)` pour le polling

[monitor.c:105](file:///Users/herizora/Development/42/Codexion/coders/monitor/monitor.c#L105) — Le monitor fait un busy-polling avec 1ms de sleep. C'est fonctionnel mais pas optimal. Un `pthread_cond_timedwait` avec le prochain deadline serait plus élégant et garantirait de ne pas dépasser la tolérance de 10ms même sous charge.

---

## ✅ Points Positifs

- **Compilation propre** : 0 warnings avec `-Wall -Wextra -Werror`
- **Pas de variables globales**
- **ThreadSanitizer propre** : aucune data race détectée sur les tests exécutés
- **AddressSanitizer propre** : aucun segfault, heap-buffer-overflow, ou use-after-free
- **Parsing robuste** : rejette correctement les entrées invalides (négatifs, non-entiers, mauvais scheduler, mauvais argc)
- **Heap (priority queue)** correctement implémenté — pas de lib standard
- **Log serialization** via `print_mutex` — fonctionne bien
- **Interruptible sleep** via `pthread_cond_timedwait` — bon design
- **README complet** avec toutes les sections requises

---

## 📋 Tableau récapitulatif

| # | Sévérité | Problème | Fichier |
|---|---|---|---|
| 1 | 🔴 **Critique** | `nanosleep()` interdit | time.c:37 |
| 2 | 🔴 **Critique** | `atol()` interdit | parsing_flag.c:58 |
| 3 | 🔴 **Critique** | Nom binaire `codexion.out` ≠ `codexion` | Makefile:5 |
| 4 | 🔴 **Critique** | 1 coder compile au lieu de burnout | dongle.c:24-25 |
| 5 | 🔴 **Critique** | Dongle mutex/cond jamais initialisés | dongle.c |
| 6 | 🔴 **Critique** | Mutexes/conds pas détruits en fin normale | simulation.c, init_coders.c |
| 7 | 🟠 **Moyen** | Return de `take_dongles` ignoré | init_coders.c:82 |
| 8 | 🟠 **Moyen** | Double set `available = 1` | action_coders.c + scheduler.c |
| 9 | 🟠 **Moyen** | Messages après burnout possibles | ft_print_format.c |
| 10 | 🟠 **Moyen** | `dongle_cooldown` est `int` pas `long` | codexion.h:55 |
| 11 | 🟠 **Moyen** | Code mort dans `parse_int_zero` | parsing_flag.c:49 |
| 12 | 🟠 **Moyen** | Overflow integer non détecté | parsing_flag.c |
| 13 | 🟡 **Mineur** | `ft_str_tolower` modifie argv | parsing_flag.c:79 |
| 14 | 🟡 **Mineur** | `cond_destroy` sur cond non init | simulation.c:32 |
| 15 | 🟡 **Mineur** | Double header 42 | calloc.c |
| 16 | 🟡 **Mineur** | Pas de newline fin de fichier | utils.h |
| 17 | 🟡 **Mineur** | Inclusion circulaire headers | utils.h ↔ codexion.h |
| 18 | 🟡 **Mineur** | Variable `DIRECTORY` non utilisée | Makefile:18 |
| 19 | 🟡 **Mineur** | Pas de règle `bonus` | Makefile |
| 20 | 🟡 **Mineur** | Monitor busy-polling 1ms | monitor.c:105 |
