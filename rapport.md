# Lab04 - Gestion de ressources partagées

Auteurs : Alberto de Sousa Lopes, Nolan Evard

## Introduction au problème

Nous devons implémenter une simulation de parcours entre deux trains avec une section de leur parcours qui est partagée.

Nous avons à disposition des fichiers qui implémentent déjà le suivi du tracer d'une locomotive avec sa gestion de vitesse et d'inertie lorsqu'on la stop.

Notre objectif est de faire en sorte que les locomotives aient un sens de priorité (laisser le passage) lorsqu'elles veulent passer dans une section du parcours qui est partagé. Cela demande d'implémenter des méthodes dans le fichier `sharedsection.h` comme `access()`, `leave()` et `release()`. Ces fonctions sont utilisés dans le fichier `locomotivebehaviour.cpp` pour implémenter la logique des locomotives. La logique des locomotives peut être implémenter par n'importe qui pour autant qu'ils aient le fichier `sharedsection.h`. Nous devons donc mettre en place un compteur d'erreur d'implémentation dans ce fichier afin d'aider le développeur à implémenter sa logique des locomotives. Ce compteur va vérifier qu'une locomotive ne sorte pas d'une section partagée (`leave()`) alors que cette locomotive n'est jamais rentré dans la section partagée (`access()`) en premier lieu. Une locomotive qui accède à une section partagée (`access()`) ne peut pas en sortir (`leave()`) avec une direction différente du point d'entrée et la deuxième locomotive ne peut pas en sortir à la place de la première. Nous devons aussi mettre un arrêt d'urgence capable d'arrêter toutes les locomotives et de ne pas leur permettre de se redémarrer.

Cette section partagée est une *resource partagée* et donc il faut la faire fonctionner concurentiellement parlant.

## Choix d'implémentation

Dans cette section, vous **décrivez** vos choix et votre logique pour résoudre le problème posé. Ce que nous attendons de vous, c'est une explication claire et concise. Nous ne voulons pas que vous copiez votre code dans le rapport en disant : "Voilà ce que j'ai fait." Aucun code ne doit apparaître dans ce rapport. Expliquez simplement vos choix, les raisonnements que vous avez suivis, etc.

## Tests effectués

Les trois tests qui nous ont été donné, passent avec brio. Nous avons rajouté de nouveaux tests pour essayer de trouver des cas limites à nos implémentations. Puisque pas mal des tests vérifient si l'on utilise correctement les fonctions `access()`, `leave()` et `release()`, nous ferons référence respectivement à eux via ces acronymes : **A**, **L** et **R**. Des acronymes de directions seront aussi utilisé pour illustrer les sens des locomotives : **D1** et **D2**.

Tous les tests rajouté passent aussi avec brio, voici ce que nous testons en plus :

### TwoDifferentDirection_SerializesCorrectly

- Ordre :
    - loco1 : A(D1)-->L(D1)-->R
    - loco2 : A(D2)-->L(D2)

- Test 2 locomotives de sens opposé qui arrivent à accéder l'un après l'autre à la section partagée correctement.

### SecondLoco_LeaveWrongDirection_IsError

- Ordre :
    - loco1 : A(D1)-->L(D1)-->R
    - loco2 : A(D2)-->L(D1)
