# PCO - lab02 - Prise en main des PcoThreads

**Auteur** : Nolan Evard

## Introduction au problème

Pour déterminer si un nombre est premier, il existe plusieurs méthodes. Il existe des algorithmes rapides et efficaces comme le "Miller-Rabin primality test" ou le "AKS primality test". Cependant,ils sont plus complexes à implémenter. La méthode la plus simple consiste à vérifier si le nombre est divisible par un autre nombre entre 2 et la racine carrée du nombre. Si le nombre n'est divisible par aucun de ces nombres, il est premier. Sinon, il ne l'est pas.

Cependant cette méthode peut être lente pour les grands nombres. Pour améliorer la performance, on peut tirer profit du multi-threading.

## Choix d'implémentation

Pour répartir les calculs entre les différents threads, j'ai choisi de diviser l'intervalle des nombres à tester en sous-intervalles égaux. Chaque thread se voit attribuer un sous-intervalle et vérifie si le nombre est divisible par un nombre dans ce sous-intervalle. Si un thread trouve un diviseur, il met à jour une variable partagée dans la classe `PrimeNumberDetectorMultiThread` pour indiquer que le nombre n'est pas premier. Les autres threads peuvent alors arrêter leur travail.

Chaque thread vérifie à chaque itération si un autre thread a déjà trouvé un diviseur (si la variable partagée est à `true`). J'ai décidé de vérifier à chaque itération car vérifier tous les N itérations n'avait pas un impact significatif sur les performances. Ceci est peut-être dû au fait que je fais les tests de manière "native" sur ma machine et non pas dans une machine virtuelle.

## Tests effectués

Comme demandé pour les questions j'ai testé avec des nombres de threads différents pour voir l'impact sur les performances. 

J'ai également testé différents nombres premiers et non premiers avec le `main.cpp` fourni. Le seul soucis auquel je me suis heurté est le fait que j'avais oublié d'inversé le booléen retourné par la fonction `isPrime` dans la version multi-thread. En effet, si un diviseur est trouvé, la variable `isNumberPrime` est mise à `true`, mais cela signifie que le nombre n'est pas premier (petit erreur d'inattention :) )

## Questions

> Mesurez le gain de temps produit par votre version multi-threadée en faisant varier le nombre de threads. Que remarquez-vous ?

**Réponse:** Jusqu'à 4 threads, le temps d'exécution diminue significativement. Au delà, le gain de temps se stabilise voire augmente légèrement. Pourtant ma machine dispose de 8 coeurs physiques. Je pense que cela est dû au fait que le nombre de threads dépasse le nombre de coeurs disponibles (d'autres sont utilisés par l'OS ou d'autres processus), ce qui entraîne une surcharge de gestion des threads par le système d'exploitation.

> Le gain de vitesse est-il linéaire avec le nombre de threads ? (Indiquez le nombre de threads alloués à la VM, il peut être changé dans les settings, ainsi que le nombre de threads de votre machine). Il y a-t-il une différence pour les nombre premiers et non premiers ?

**Réponse:** Non il ne l'est pas. Voici ci dessous un tableau récapitulatif des temps d'exécution en secondes pour différents nombres de threads, en utilisant le nombre 99194853094755497 (premier).

| Nombre de threads | Temps d'exécution (ms) single-thread | Temps d'exécution (ms) multi-thread | rapport (single/multi) |
|-------------------|-------------------------------------|------------------------------------|---------|
| 2                 | 713           | 371          | **1.92**    |
| 3                 | 710           | 259          | **2.74**    |
| 4                 | 702           | 195          | **3.60**    |
| 5                 | 718           | 237          | **3.03**    |
| 6                 | 719           | 212          | **3.39**    |
| 7                 | 720           | 220          | **3.27**    |
| 8                 | 715           | 200          | **3.57**    |

On peut voir que le gain de vitesse n'est pas linéaire avec le nombre de threads. Le gain est plus significatif jusqu'à 4 threads, puis il se stabilise. Cela est probablement dû, comme mentionné précédemment, au fait que le nombre de threads dépasse le nombre de coeurs disponibles.