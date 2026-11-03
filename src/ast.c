/**
* @file ast.c
 * @brief Abstract syntax tree: node constructors and the cleanup registry
 * Project: Compiler IFJ26
 *
 * @author David Vencalek <xvencad00>
 */

static char *copy_string(const char *s)
{
    if (s == NULL)
    {
        return NULL;
    }
    size_t size = strlen(s) + 1;
    char *copy = malloc(size);
    if (copy == NULL)
    {
        out_of_memory();
    }
    memcpy(copy, s, size);
    return copy;
}