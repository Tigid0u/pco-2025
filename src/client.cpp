/*  _____   _____ ____    ___   ___ ___  ____
 * |  __ \ / ____/ __ \  |__ \ / _ \__ \| ____|
 * | |__) | |   | |  | |    ) | | | | ) || |___
 * |  ___/| |   | |  | |   / /| | | |/ / |____|
 * | |    | |___| |__| |  / /_| |_| / /_  ____|
 * |_|     \_____\____/  |____|\___/____||_____|
 */
// Modifications à faire dans le fichier

#include "client.h"
#include <unistd.h>

#include <iostream>

int Client::_nextId = 0;

Client::Client(GraphicSalonInterface *interface, std::shared_ptr<SalonClientInterface> salon)

    : _interface(interface), _salon(salon),  _clientId(_nextId++)
{
    _interface->consoleAppendTextClient(_clientId, "Salut, prêt pour une coupe !");
}

void Client::run()
{
    // TODO

    while(_salon->isInService()) {
        if (_salon->accessSalon(_clientId)) {
            // Entered the salon
            _interface->consoleAppendTextClient(_clientId, "Je rentre dans le salon");

            _interface->consoleAppendTextClient(_clientId, "Je vais me faire couper les cheveux !");
            _salon->goForHairCut(_clientId);

            _interface->consoleAppendTextClient(_clientId, "Je vais attendre que mes cheuveux repoussent !");
            _salon->waitingForHairToGrow(_clientId);
        } else {
            // Cannot enter the salon
            _interface->consoleAppendTextClient(_clientId, "Je vais aller me promener !");
            _salon->walkAround(_clientId);
        }
    }
    _interface->consoleAppendTextClient(_clientId, "Le salon est fermé... Zut !");
    _salon->goHome(_clientId);

}
