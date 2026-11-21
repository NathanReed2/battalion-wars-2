// The script thread base.
#include "game/net/cGameScript.h"
#include "game/cCheatCodeReaderBase.h"

// empty virtual of cCheatCodeReaderBase
void cCheatCodeReaderBase::drawOverlay() {}

cGameScript::cGameScript(const cFxString8& name) : mbTriggered(0), mName(name) {
}
// the header's inline destructor
