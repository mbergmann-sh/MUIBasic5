/*
 * MUIBasic5 - texts of the IDE in the language of the user.
 */
#include <proto/locale.h>
#define MUIBasic5_ARRAY             /* before ide.h: numbers and texts */
#include "mb5_strings.h"
#include "ide.h"

static struct Catalog *catalog;

void locale_open(void)
{
    catalog = OpenCatalog(NULL, (CONST_STRPTR)"MUIBasic5.catalog",
                          OC_BuiltInLanguage, (Tag)"english", OC_Version, 0, TAG_DONE);
}

void locale_close(void)
{
    CloseCatalog(catalog);
    catalog = NULL;
}

const char *txt(LONG id)
{
    return (const char *)GetCatalogStr(catalog, id, MUIBasic5_Array[id].cca_Str);
}
