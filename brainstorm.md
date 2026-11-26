# 🧠 Guide de Soutenance & Principes Clés — Codexion 1.5

Ce document rassemble **l'ensemble des concepts théoriques, choix d'architecture, structures de données et questions pièges** nécessaires pour réussir l'évaluation du projet **Codexion**.

---

## Sommaire
1. [Contexte & Règles du Projet](#1-contexte--règles-du-projet)
2. [Architecture Multi-Threads & Modèle de Concurrence](#2-architecture-multi-threads--modèle-de-concurrence)
3. [Primitives de Synchronisation POSIX](#3-primitives-de-synchronisation-posix)
4. [Problèmes de Concurrence & Conditions de Coffman](#4-problèmes-de-concurrence--conditions-de-coffman)
5. [Ordonnancement : FIFO vs EDF](#5-ordonnancement--fifo-vs-edf)
6. [Structure de Données : Le Min-Heap (File de Priorité)](#6-structure-de-données--le-min-heap-file-de-priorité)
7. [Cas Limites (Edge Cases) à Connaître](#7-cas-limites-edge-cases-à-connaître)
8. [Questions Pièges en Évaluation & Réponses Idéales](#8-questions-pièges-en-évaluation--réponses-idéales)
9. [Préparation au Recode (Modification en direct)](#9-préparation-au-recode-modification-en-direct)

---

## 1. Contexte & Règles du Projet

Codexion est une variante avancée du problème classique des **Philosophes d'Edsger Dijkstra (Dining Philosophers)** :
- **Ressources partagées** : Des dongles USB disposés en cercle entre chaque paire de codeurs. $N$ codeurs $\implies N$ dongles.
- **Règle d'or de la compilation quantique** : Compiler nécessite impérativement **deux dongles simultanément** (un à gauche, un à droite).
- **Phases mutuellement exclusives** :
  $$\text{Compile} \longrightarrow \text{Debug} \longrightarrow \text{Refactor} \longrightarrow \text{Compile} \dots$$
- **Dongle Cooldown** : Lorsqu'un dongle est reposé sur la table, il est en « refroidissement » pendant `dongle_cooldown` ms et ne peut être repris par personne.
- **Burnout** : Si un codeur passe plus de `time_to_burnout` ms sans commencer une compilation (depuis le début de la simulation ou depuis le début de sa dernière compilation), il meurt d'épuisement (**burnout**).
- **Fin de la simulation** : 
  1. Dès qu'un codeur fait un burnout.
  2. Dès que chaque codeur a compilé au moins `number_of_compiles_required` fois.

---

## 2. Architecture Multi-Threads & Modèle de Concurrence

### Les 3 types de threads du programme

| Thread | Rôle | Routine associée |
|---|---|---|
| **Codeurs ($N$ threads)** | Représente le cycle de vie de chaque développeur (`compile` $\to$ `debug` $\to$ `refactor`). | `coder_routine()` |
| **Scheduler (1 thread)** | Arbitre l'attribution des dongles de manière centralisée, équitable et atomique. | `scheduler_routine()` |
| **Monitor (1 thread)** | Surveille la santé de tous les codeurs et détecte les burnouts avec précision. | `monitor_routine()` |

### Pourquoi un Scheduler Thread dédié ? (Choix Architectural Majeur)
Dans une approche naïve décentralisée, chaque codeur essaie de verrouiller son mutex gauche puis son mutex droit. Cette approche mène soit à des deadlocks (interblocages), soit à une famine arbitraire.
Un **Scheduler dédié** permet :
1. D'arbitrer l'accès selon une politique globale stricte (**FIFO** ou **EDF**).
2. D'attribuer les deux dongles **de manière atomique** (les deux ou aucun).
3. D'éviter le **Head-of-Line Blocking** pour faire compiler plusieurs codeurs en parallèle.

---

## 3. Primitives de Synchronisation POSIX

### Mutexes (`pthread_mutex_t`)
Un mutex garantit l'**exclusion mutuelle** : un seul thread peut entrer dans la section critique protégée.

- **`sim->scheduler_mutex`** : Protège la file de priorité (`sim->heap`) et l'état des dongles (`available`, `available_at`).
- **`sim->state_mutex`** : Protège les variables globales de simulation (`sim->stop`, `last_compile_start`, `compile_count`).
- **`sim->print_mutex`** : Protège la sortie standard (`printf`) pour éviter l'entrelacement de deux logs sur la même ligne.
- **`coder->mutex`** : Protège le flag d'autorisation individuel `coder->granted`.

### Variables de Condition (`pthread_cond_t`)
Une variable de condition permet d'endormir un thread **sans consommer de CPU** (*zero busy-waiting*) jusqu'à ce qu'un autre thread le prévienne.

- **`sim->scheduler_cond`** : Réveille le scheduler dès qu'un événement survient (nouveau dongle disponible, requête soumise, arrêt).
- **`sim->sleep_cond`** : Utilisé par `interruptible_sleep` pour endormir les codeurs pendant leurs phases de travail, tout en permettant un réveil immédiat en cas d'arrêt.
- **`coder->cond`** : Réveille spécifiquement un codeur dès que le scheduler lui accorde ses dongles.

### Points Techniques Fondamentaux à Maîtriser

#### 1. Pourquoi une boucle `while` autour de `pthread_cond_wait` ?
```c
pthread_mutex_lock(&coder->mutex);
while (!coder->granted && !simulation_stopped(sim))
    pthread_cond_wait(&coder->cond, &coder->mutex);
```
Deux raisons indispensables :
- **Spurious Wakeup (Réveil intempestif)** : La norme POSIX autorise le système d'exploitation à réveiller un thread en attente même si aucun signal n'a été émis.
- **Vérification de la condition** : Si plusieurs threads sont réveillés par un `broadcast`, le premier réveillé peut consommer la ressource. Les autres doivent revérifier et se rendormir si la ressource n'est plus là.

#### 2. Différence entre `pthread_cond_signal` et `pthread_cond_broadcast`
- `signal` : Réveille **un seul** thread en attente sur la condition.
- `broadcast` : Réveille **tous** les threads en attente sur la condition (utilisé lors de l'arrêt de la simulation ou de la libération d'un dongle).

#### 3. Qu'est-ce que `interruptible_sleep()` ?
Au lieu d'utiliser un simple `usleep(duration)` bloquant, `interruptible_sleep` utilise `pthread_cond_timedwait`. Si un autre codeur fait un burnout pendant que le codeur dort, le monitor broadcast `sleep_cond`, et tous les codeurs se réveillent **instantanément** pour quitter proprement la simulation.

---

## 4. Problèmes de Concurrence & Conditions de Coffman

### Data Race vs Race Condition
- **Data Race** : Deux threads accèdent au même emplacement mémoire en même temps, sans verrou de synchronisation, et au moins un accès est une écriture. C'est un comportement indéfini (UB).
- **Race Condition** : Défaut de conception logique où le résultat final dépend de l'ordre d'ordonnancement non déterministe des threads par l'OS.

### Les 4 Conditions de Coffman (Deadlock)
Un deadlock ne peut survenir que si **les 4 conditions suivantes sont réunies simultanément**. Codexion brise ces conditions :

| Condition | Définition | Comment Codexion la neutralise |
|---|---|---|
| **1. Exclusion Mutuelle** | Une ressource ne peut être tenue que par un thread à la fois. | Inhérente au dongle matériel. Maintenue sous `scheduler_mutex`. |
| **2. Hold and Wait** | Un thread détient une ressource tout en attendant d'en acquérir une autre. | **Éliminée !** L'acquisition est **atomique**. Le codeur ne prend jamais 1 dongle en attendant le 2e. Le scheduler donne les 2 simultanément ou rien. |
| **3. Non-Préemption** | Une ressource ne peut pas être arrachée de force à un thread. | Respectée (on n'arrache pas un dongle à un codeur qui compile). |
| **4. Circular Wait** | Une chaîne circulaire de threads attend chacun la ressource du voisin. | **Brisée !** Grâce à l'acquisition atomique et au scheduler global, aucune boucle d'attente ne peut se former. |

### Le piège du Head-of-Line (HoL) Blocking & Compilation Parallèle
- **Le piège** : Si le scheduler regarde uniquement la tête du tas (`heap_peek`) et que ce premier codeur ne peut pas compiler (dongle adjacent occupé), un scheduler naïf s'endort. Tous les codeurs derrière lui sont bloqués, même ceux qui n'ont aucun conflit !
- **Notre solution** : `find_ready_request()` parcourt les requêtes pour trouver le codeur de plus haute priorité **dont les 2 dongles sont libres et refroidis**. Dès qu'il est servi, le scheduler boucle pour en servir un second (ex: Coder 1 et Coder 3 à $t=0$).
- **Résultat** : Jusqu'à $\lfloor N / 2 \rfloor$ codeurs compilent en même temps (ex: 2 codeurs simultanés pour 4 ou 5 codeurs).

---

## 5. Ordonnancement : FIFO vs EDF

### 1. FIFO (First-In, First-Out)
- Les requêtes sont traitées dans l'ordre strict de leur arrivée (`request_time`).
- Garantit l'absence de famine (*starvation free*) car chaque requête progresse dans la file.

### 2. EDF (Earliest Deadline First)
- C'est l'algorithme optimal en ordonnancement temps réel sur monoprocesseur.
- **Calcul de la deadline** :
  $$\text{deadline} = \text{last\_compile\_start} + \text{time\_to\_burnout}$$
- Donne systématiquement la priorité au codeur qui a la date d'échéance la plus proche (celui qui risque de mourir le plus tôt).
- **Vivacité (Liveness)** : Le sujet exige qu'aucun codeur ne meure de faim sous EDF si les paramètres sont faisables.

### 3. Tie-Breaking Déterministe
En cas d'égalités de dates (fréquent au démarrage à $t=0$) :
1. En **FIFO** : `request_time` $\to$ si égalité $\to$ `coder_id`.
2. En **EDF** : `deadline` $\to$ si égalité $\to$ `request_time` $\to$ si égalité $\to$ `coder_id`.

---

## 6. Structure de Données : Le Min-Heap (File de Priorité)

Le sujet exige une **Priority Queue sous forme de Heap** (sans utiliser de lib externe).

### Pourquoi un Tas Binaire (Binary Heap) ?
- Un tableau non trié nécessite $O(N)$ pour trouver le minimum.
- Une liste triée nécessite $O(N)$ à l'insertion.
- **Le Min-Heap offre $O(\log N)$ à l'insertion et $O(\log N)$ à l'extraction**, avec un accès à la racine en $O(1)$.

### Formules mathématiques des indices dans le tableau
Dans un tableau continu `requests[i]` :
- **Parent de l'élément $i$** : $\lfloor (i - 1) / 2 \rfloor$
- **Enfant gauche** : $2i + 1$
- **Enfant droit** : $2i + 2$

### Les 4 Opérations Clés
1. **`heap_up(index)` (Sift-Up)** :
   Compare l'élément avec son parent. S'il est plus prioritaire, échange et remonte jusqu'à la racine.
2. **`heap_down(index)` (Sift-Down)** :
   Compare l'élément avec ses deux enfants. S'il est moins prioritaire que le plus petit enfant, échange et descend jusqu'à une feuille.
3. **`heap_insert(request)`** :
   Ajoute la requête à la fin du tableau (`size++`) et appelle `heap_up(size - 1)`.
4. **`heap_remove_at(index)` (Suppression arbitraire)** :
   Pour retirer un élément accordé au milieu du tas :
   - Remplace `requests[index]` par le dernier élément `requests[size - 1]`.
   - Décrémente la taille (`size--`).
   - Applique `heap_down(index)` puis `heap_up(index)` pour restaurer l'invariant du tas en $O(\log N)$.

---

## 7. Cas Limites (Edge Cases) à Connaître

1. **Cas d'un seul codeur (`./codexion 1 800 200 200 200 3 50 fifo`)** :
   - Sujet : *"If there is only one coder, there should be only one dongle on the table."*
   - Un codeur a besoin de 2 dongles pour compiler.
   - Comportement : Le codeur prend l'unique dongle (`has taken a dongle`), attend le deuxième qui n'existe pas, et **burnout précisément à `time_to_burnout` ms** ($\pm 10$ ms).
2. **Cooldown nul (`dongle_cooldown = 0`)** :
   - Les dongles sont réutilisables immédiatement dès leur libération sans attendre.
3. **Précision des 10 ms du Burnout** :
   - Le sujet exige que le message de burnout s'affiche **au plus 10 ms après la mort réelle**. Notre boucle de surveillance dort par tranches de 100 $\mu$s avec `usleep(100)` pour une détection quasi instantanée.
4. **Validité des Arguments** :
   - Refuser tout argument négatif (sauf cooldown $\ge 0$).
   - Refuser les valeurs non numériques et les overflows d'entiers (`LONG_MAX`).
   - Parser sans `atol` (fonction non autorisée).

---

## 8. Questions Pièges en Évaluation & Réponses Idéales

### Q1 : « Pourquoi n'as-tu pas mis un mutex par dongle plutôt qu'un scheduler global ? »
> **Réponse** : *« Un mutex par dongle avec verrouillage direct par les threads mène soit au problème classique du Deadlock (circular wait si 1 prend gauche puis droite, 2 prend gauche puis droite...), soit nécessite une hiérarchie stricte d'adresses qui favorise toujours les mêmes codeurs. De plus, le sujet exige un arbitrage strict selon une politique FIFO ou EDF avec cooldown. Un scheduler dédié avec un état global protégé permet une attribution atomique sans hold-and-wait, une gestion fluide des cooldowns et l'élimination du Head-of-Line blocking. »*

### Q2 : « Que se passe-t-il si deux codeurs ont exactement la même deadline en EDF ? »
> **Réponse** : *« Le sujet précise que les égalités doivent être résolues de manière strictement déterministe. Dans notre comparateur `compare_request`, si les deadlines sont identiques, nous départageons par l'heure de requête (`request_time`, celui qui attend depuis le plus longtemps), puis par l'identifiant du codeur (`coder_id`). Cela garantit un comportement 100% reproductible. »*

### Q3 : « Pourquoi ton code ne fait pas de busy-waiting quand un dongle est en cooldown ? »
> **Réponse** : *« Le scheduler calcule la date minimale de disponibilité parmi les candidats (`get_min_cooldown`). Si aucun codeur ne peut passer immédiatement mais qu'un dongle refroidit, le scheduler s'endort avec `pthread_cond_timedwait` jusqu'à cet instant précis. Il ne consomme donc aucun cycle CPU inutile. »*

### Q4 : « Pourquoi vérifier `simulation_stopped` après avoir été réveillé d'un `wait_for_grant` ? »
> **Réponse** : *« Si le simulateur s'arrête (parce qu'un autre codeur a brûlé ou que le quota de compilations est atteint), le monitor ou le scheduler réveille tous les threads via un broadcast. Le codeur doit alors vérifier immédiatement si l'arrêt a été sonné avant de tenter de prendre des dongles ou de compiler. »*

---

## 9. Préparation au Recode (Modification en direct)

Le Chapitre VIII du sujet stipule qu'une petite modification en direct peut être demandée par l'évaluateur pour valider votre compréhension. Voici les modifications typiques et comment les réaliser en 2 minutes :

### Scénario 1 : Inverser le Tie-Breaker (plus grand ID en premier)
- **Fichier** : `coders/scheduler/request.c`
- **Ligne** : dans `compare_request()`
- **Action** : Remplacer `return (a.coder_id < b.coder_id);` par `return (a.coder_id > b.coder_id);`.

### Scénario 2 : Ajouter l'ID du dongle dans le log de prise
- **Fichier** : `coders/coders/action_coders.c`
- **Action** : Passer `coder->left->id` et `coder->right->id` à une version modifiée de `print_format`.

### Scénario 3 : Afficher le nombre total de compilations à la fin
- **Fichier** : `coders/codexion.c`
- **Action** : Dans `main()` ou après `join_simulation()`, faire une boucle sur les codeurs et sommer `sim.coders[i].compile_count` avant d'afficher le résultat.
