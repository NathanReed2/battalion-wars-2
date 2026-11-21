// What the Tequila node classes (cTequilaNode) call of the effect file reader and writer (tequilaFile) and of the other code
// around them. Parameters are unnamed; names are in the trailing comments.
#ifndef GAME_TEQUILAFILE_H
#define GAME_TEQUILAFILE_H

#include "game/gtypes.h"

struct sTequilaReader;
struct sTequilaWriter;
struct sTequilaParam;
struct sTequilaNodeList;
struct sTequilaNodeChain;
class cTequilaNode;

extern "C" {
// reads the next property of a node: the tag, the integer, a float, the text and the parameter record it found
// (a tag of 6 ends the node)
int tequilaReadParameterLine(sTequilaReader*, int*, int*, f32*, char*, sTequilaParam*);   // (reader, tag, value, aux, text, param)
// the writers: a line "<parameter name> <value>" for the parameter index (the parameter record: several lines)
void tequilaWriteInt(sTequilaWriter*, int, int);   // (writer, id, integer)
void tequilaWriteFloat(sTequilaWriter*, int, f32);   // (writer, id, float)
void tequilaWriteText(sTequilaWriter*, int, const char*);   // (writer, id, text)
void tequilaWriteNodeName(sTequilaWriter*, int, cTequilaNode*);   // (writer, id, node)
void tequilaWriteParam(sTequilaWriter*, int, const sTequilaParam*);   // (writer, id, parameter)
void tequilaReaderClearSlots(sTequilaReader*);
void tequilaReaderResolveNodeRefs(sTequilaReader*, sTequilaNodeChain*);   // (reader, chain)
// the reader records where a node reference found in the file has to go
void tequilaReaderSetNodeSlot(sTequilaReader*, int, cTequilaNode**);   // (reader, id, where the node goes)
void tequilaReaderCopyParam(sTequilaReader*, int, const sTequilaParam*, sTequilaParam*);   // (reader, id, the record read, where it goes)
sTequilaNodeList* tequilaFindOrCreateSet(const char*, int);   // (name, blend mode)
const char* tequilaGetParameterName(int index);
int tequilaCompareNameWithNode(const char* name, cTequilaNode** node);
}

#endif
