# Lab05 - Gestion de ressources par moniteurs Mesa

Auteurs : Alberto de Sousa Lopes, Nolan Evard

## Introduction au problème

Nous devons implémenter une simulation d'emprunt de vélo de différents types pour des personnes dans des sites contenant un certains nombre de vélo disponible et faire la gestion du stock de ces sites.

Pour réaliser la gestion de stocks de vélos sur les différents sites existant, nous allons utiliser des moniteurs Mesa.

## Choix d'implémentation

Dans cette section, vous **décrivez** vos choix et votre logique pour résoudre le problème posé. Ce que nous attendons de vous, c'est une explication claire et concise. Nous ne voulons pas que vous copiez votre code dans le rapport en disant : "Voilà ce que j'ai fait." Aucun code ne doit apparaître dans ce rapport. Expliquez simplement vos choix, les raisonnements que vous avez suivis, etc.

### `bikstation.h/cpp`

C'est dans ces fichiers que l'on va gérer les stocks des vélos avec des montieurs Mesa.

**Attributs**

- `PcoConditionVariable bikeEmpty` : sert à faire attendre les personnes essayant d'obtenir un vélo alors qu'il n'y en a plus
- `PcoConditionVariable bikeFull` : sert à faire attendre les personnes essayant de ranger leur vélo alors qu'il n'y a plus de place
- `mutable PcoMutex mutex` : sert à avoir une exclusion mutuel. le `mutable` nous permet d'utiliser les mutex dans des méthodes dites "const", autrement le compilateur ne nous laisse pas compiler car lorsqu'on fait un `mutex.lock()` et `mutex.unlock()`, c'est comme si on modifiait l'état de l'objet `mutex`
- `uint64_t nextPutTicket` : sert à attribuer à une personne un numéro unique pour gérer l'ordre de passage lorsqu'il veut déposer son vélo
- `uint64_t ticketBeingServedPut` : sert à savoir quel numéro unique (personne) ,obtenu via `nexPutTicket`, à le droit de déposer son vélo
- `uint64_t nextGetTicket` : sert à attribuer à une personne un numéro unique pour gérer l'ordre de passage lorsqu'il veut prendre un vélo
- `uint64_t ticketBeingServedGet` : sert à savoir quel numéro unique (personne) ,obtenu via `nexGetTicket`, à le droit de prendre un vélo

**Méthodes**

Pour garantir un ordre de passage chez les personnes qui viennet déposer et prendre des vélos, nous utilisons un système de tickets. À chaque nouvel arrivé d'une personne, un ticket avec un numéro unique discret est généré permettant de savoir dans quel ordre les personnes sont arrivées et ainsi donner une priorité aux personnes ayant reçu leur numéro avant d'autres. Cela ressemble aux système de tickets d'ordre lors d'une command faites dans un fast-food par exemple.

Pour plus d'informations sur les méthodes qui suivent, veuillez-vous référer aux commentaires dans le fichier correspondant `bikestations.h` ou `bikestations.cpp`.

Lorsque `ending()` est appelé, tous les threads en attentes sont réveillés et pourront sortir de leur fonction grâce à une condition qui vérifie si cette fonction a été appelée.

- `putBike()` : une personne peut déposer son vélo pour autant qu'il n'y ait personne devant lui en attente et que le site soit rempli. Nous utilisons un moniteur de Mesa pour gérer ces deux conditions. Un système de ticket pour les personnes venant déposer leur vélo est implémenté
- `popBikeType()` : sert à trouver un type de vélo spécifique, le retirer du stock du site et le retourner
- `getBike()` : sert à obtenir un vélo pour autant qu'il y ait un vélo du type souhaité et que ce soit son tour de passage. Nous utilisons un moniteur de Mesa pour gérer ces deux conditions. Un système de ticket pour les personnes venant prendre un vélo est implémenté
- `addBikes()` : un mutex est utilisé dans cette fonction pour protéger les données liées aux vélos du site. La méthode permet de déposer plusieurs vélos et ce sans dépasser la capacité max du site. Le reste des vélos qui n'ont pas pu être déposé sont retournés
- `getBikes()` : un mutex est utilisé dans cette fonction pour protéger les données liées aux vélos du site. La méthode permet de prendre plusieurs vélos dans l'ordre des types de vélo en commençant par les plus vieux et ce, jusqu'à ce qu'il n'y ait plus de vélo dans le site ou bien lorsque le nombre de vélo, à prendre, voulu est atteint. Le reste des vélos qui n'ont pas pu être pris sont retournés
- `countBikesOfType()` : mutex utilisé pour protégé le stock de vélo. Permet de compter le nombre de vélo en stock d'un certain type
- `nbBikes()` : mutex utilisé pour protégé la variable de stockage des vélos. Permet d'obtenir le nombre de vélo totaux dans le site
- `ending()` : sert à libéré toutes les personnes en attentes de récupérer un vélo ou d'en déposer un

## Tests effectués

Les tests sont importants, ne les négligez pas. Le but d'un test n'est pas simplement de valider votre code dans un cas simple et de s'arrêter là. Il ne s'agit pas non plus de faire tourner votre programme de plus en plus longtemps. Réfléchissez aux moments potentiellement critiques de l'exécution du programme et cherchez à le faire planter ! C'est également ce que nous ferons lors de la correction. :)
