#ifndef CHARACTER_SELECTOR_H
#define CHARACTER_SELECTOR_H

namespace fallout {

int characterSelectorOpen();
bool characterSelectorLoadPremade(int index);

void premadeCharactersInit();
void premadeCharactersExit();

} // namespace fallout

#endif /* CHARACTER_SELECTOR_H */
