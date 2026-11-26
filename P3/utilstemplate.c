#include "utils.h"

int no_deleted_registers = NO_DELETED_REGISTERS;

void replaceExtensionByIdx(const char *fileName, char * indexName) {
    return;
}


bool createTable(const char *tableName)
{
  FILE *f;
  int firstDeleted = -1, len = strlen(tableName);

  if (tableName == NULL || len < 4 || strcmp(tableName + len - 4, ".dat") != 0)
    return false;

  /* Try opening the existing file */
  f = fopen(tableName, "rb");

  if (f == NULL)
  {
    /* Create the file if it doesn't exist */
    f = fopen(tableName, "wb");

    if (f == NULL)
      return false;

    /* Initialize header */
    if (fwrite(&firstDeleted, sizeof(int), 1, f) != 1)
    {
      fclose(f);
      return false;
    }
  }
}

bool createIndex(const char *tableName)
{
  FILE *f;
  char indexName[260];
  int header[2] = {-1, -1};
  int len;

  if (tableName == NULL)
    return false;

  len = strlen(tableName);

  if (len < 4 || strcmp(tableName + len - 4, ".dat") != 0)
    return false;

  strcpy(indexName, tableName);
  strcpy(indexName + len - 4, ".idx");

  /* Check if index already exists */
  f = fopen(indexName, "rb");

  if (f == NULL)
  {
    /* Create index file */
    f = fopen(indexName, "wb");

    if (f == NULL)
      return false;

    if (fwrite(header, sizeof(int), 2, f) != 2)
    {
      fclose(f);
      return false;
    }
  }

  return fclose(f) == 0;
}

void printnode(size_t _level, size_t level,
               FILE * indexFileHandler, int node_id, char side) {
    return;
}

void printTree(size_t level, const char * indexName)
{
    return;
}

bool findKey(const char *bookid, const char *indexName, int *nodeIDOrDataOffset)
{
  FILE *fp;
  int root, current;
  Node node;
  int comparison;

  if (bookid == NULL || indexName == NULL || nodeIDOrDataOffset == NULL)
    return false;

  fp = fopen(indexName, "rb");
  if (fp == NULL)
    return false;

  /* Read the root pointer from the header */
  if (fread(&root, sizeof(int), 1, fp) != 1) 
  {
    fclose(fp);
    return false;
  }

  current = root;
  *nodeIDOrDataOffset = -1;

  /* Empty tree */
  if (current == -1) 
  {
    fclose(fp);
    return false;
  }

  while (current != -1) 
  {

    /* Move to the current node */
    if (fseek(fp, INDEX_HEADER_SIZE + current * sizeof(Node), SEEK_SET) != 0) 
    {
      fclose(fp);
      return false;
    }

    /* Read the node */
    if (fread(&node, sizeof(Node), 1, fp) != 1) 
    {
      fclose(fp);
      return false;
    }

    /* Compare the keys */
    comparison = strncmp(bookid, node.book_id, PK_SIZE);

    /* Key found */
    if (comparison == 0) 
    {
      *nodeIDOrDataOffset = node.offset;
      fclose(fp);
      return true;
    }

    
    *nodeIDOrDataOffset = current;

    /* Key is smaller: move left */
    if (comparison < 0)
      current = node.left;
    /* Key is greater: move right */
    else
      current = node.right;
  }

  fclose(fp);
  return false;
}

bool addIndexEntry(char * book_id,  int bookOffset, char const * indexName) {
    return true;
}

bool addTableEntry (Book *book, const char *dataName, const char *indexName )
{
  FILE *Table;
  int nodeIDOrDataOffset, header, current;
  int next, title_len;

  if(book == NULL || dataName == NULL || indexName == NULL)
    return false;

  /* Check if already there*/
  if (findKey(book->book_id, indexName, &nodeIDOrDataOffset))
    return false;

  Table = fopen(dataName, "r+b");
  if (Table == NULL)
    return false;

  if (fread(&header, sizeof(int), 1, Table) != 1)
  {
    fclose(Table);
    return false;
  }

  if (header != -1)
  {
    current = header;
    while (current != -1)
    {
      fseek(Table, current, SEEK_SET);
      fread(&next, PK_SIZE, 1, Table);
      fread(&title_len,sizeof(int), 1, Table);
      if (title_len >= book->title_len)
      {
        fseek(Table, current, SEEK_SET);
        fwrite(book->book_id, PK_SIZE, 1, Table);
        fwrite(book->title_len, sizeof(int), 1, Table);
        fwrite(book->title, book->title_len, 1, Table);
        /* Need to update deleted list */
        addIndexEntry(&book->book_id, current, indexName);
        return true;
      }else
        current = next; /*offset from deleted list is saved in book_id*/
    }
  }

  fseek(Table, 0, SEEK_END);
  fwrite(book->book_id, PK_SIZE, 1, Table);
  fwrite(book->title_len, sizeof(int), 1, Table);
  fwrite(book->title, book->title_len, 1, Table);

}