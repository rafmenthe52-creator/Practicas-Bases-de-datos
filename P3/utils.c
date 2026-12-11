#include "utils.h"
#include <string.h>

int no_deleted_registers = NO_DELETED_REGISTERS;

void replaceExtensionByIdx(const char *fileName, char *indexName)
{
  int len;

  if (fileName == NULL || indexName == NULL)
    return;

  len = strlen(fileName);

  if (len < 4)
    return;

  strcpy(indexName, fileName);
  strcpy(indexName + len - 3, "idx");
}


bool createTable(const char *tableName)
{
  FILE *f;
  int firstDeleted = -1, len;

  if (tableName == NULL)
    return false;

  len = strlen(tableName);

  if (len < 4 || strcmp(tableName + len - 4, ".dat") != 0)
    return false;

  char indexName[len + 1];

  /* Try opening the existing file */
  f = fopen(tableName, "rb");

  if (f == NULL)
  {
    f = fopen(tableName, "wb");

    if (f == NULL)
      return false;

    if (fwrite(&firstDeleted, sizeof(int), 1, f) != 1)
    {
      fclose(f);
      return false;
    }
  }

  if (fclose(f) != 0)
    return false;

  replaceExtensionByIdx(tableName, indexName);

  return createIndex(indexName);
}

bool createIndex(const char *indexName)
{
  FILE *f;
  int header[2] = {-1, -1};

  if (indexName == NULL)
    return false;

  /* Comprobar si el fichero ya existe */
  f = fopen(indexName, "rb");

  if (f != NULL)
    return fclose(f) == 0;

  /* Crear el fichero de indices */
  f = fopen(indexName, "wb");

  if (f == NULL)
    return false;

  if (fwrite(header, sizeof(int), 2, f) != 2)
  {
    fclose(f);
    return false;
  }

  return fclose(f) == 0;
}

void printnode(size_t _level, size_t level,
               FILE *indexFileHandler, int node_id, char side)
{
  Node node;

  if (node_id == -1 || _level > level)
    return;

  /* Localizar el nodo en el fichero */
  if (fseek(indexFileHandler, INDEX_HEADER_SIZE + node_id * sizeof(Node), SEEK_SET) != 0)
    return;

  /* Leer el nodo */
  if (fread(&node, sizeof(Node), 1, indexFileHandler) != 1)
    return;

  for (size_t i = 0; i < _level; i++)
    printf("    ");

  if (_level != 0)
    printf("%c ", side);

  /* Imprimir el nodo */
  printf("%.4s (%d): %d\n", node.book_id, node_id, node.offset);


  printnode(_level + 1, level, indexFileHandler, node.left, 'l');
  printnode(_level + 1, level, indexFileHandler, node.right, 'r');
}

void printTree(size_t level, const char *indexName)
{
  FILE *Index;
  int root;

  if (indexName == NULL)
    return;

  Index = fopen(indexName, "rb");

  if (Index == NULL)
    return;

  /* Leer el identificador de la raiz */
  if (fread(&root, sizeof(int), 1, Index) != 1)
  {
    fclose(Index);
    return;
  }

  /* Imprimir el arbol recursivamente */
  printnode(0, level, Index, root, ' ');

  fclose(Index);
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

bool addIndexEntry(char *book_id,  int bookOffset, char const * indexName) {
  FILE *Index;
  int root, deleted, nextDeleted, parentID = -1, nodeID;
  Node newNode, parent;


  if (book_id == NULL || indexName == NULL)
    return false;

  if (findKey(book_id, indexName, &parentID))   /* Para sacar parentID si existe y chequear los duplicados*/
    return false;

  /* Inicializar nodos */
  memcpy(newNode.book_id, book_id, PK_SIZE);
  newNode.left = -1;
  newNode.right = -1;
  newNode.parent = parentID;
  newNode.offset = bookOffset;

  /* Abrir archivo. Después leer la raiz y el primer borrado */
  Index = fopen(indexName, "r+b");
  if (Index == NULL)
    return false;

  if (fread(&root, sizeof(int), 1, Index) != 1 || fread(&deleted, sizeof(int), 1, Index) != 1)
  {
    fclose(Index);
    return false;
  }

  if (deleted == -1)
  {
    fseek(Index, 0, SEEK_END);
    nodeID = (ftell(Index) - INDEX_HEADER_SIZE) / sizeof(Node); /* Sacar el Id del nodo, que es basciamente su posicion medida en nodos */
  }
  else
  {
    nodeID = deleted;

    /* Ir al último borrado para leerlo y actualizar el valor de deleted al del siguiente borrado */
    fseek(Index, INDEX_HEADER_SIZE + nodeID * sizeof(Node) + PK_SIZE, SEEK_SET);

    if (fread(&nextDeleted, sizeof(int), 1, Index) != 1)
    {
      fclose(Index);
      return false;
    }

    /* Localizarse a deleted */
    fseek(Index, PK_SIZE, SEEK_SET);

    if (fwrite(&nextDeleted, sizeof(int), 1, Index) != 1)
    {
      fclose(Index);
      return false;
    }
  }

  /* Escribir el Nodo nuevo*/
  fseek(Index, INDEX_HEADER_SIZE + nodeID * sizeof(Node), SEEK_SET);

  if (fwrite(&newNode, sizeof(Node), 1, Index) != 1)
  {
    fclose(Index);
    return false;
  }

  /*actualizar root y sino actualizar los nodos anteriores para meter el nodo en el arbol */
  if (root == -1)
  {
    fseek(Index, 0, SEEK_SET);

    if (fwrite(&nodeID, sizeof(int), 1, Index) != 1)
    {
      fclose(Index);
      return false;
    }
  }
  else
  {
    fseek(Index, INDEX_HEADER_SIZE + parentID * sizeof(Node), SEEK_SET);

    if (fread(&parent, sizeof(Node), 1, Index) != 1)
    {
      fclose(Index);
      return false;
    }

    if (memcmp(book_id, parent.book_id, PK_SIZE) < 0)
      parent.left = nodeID;
    else
      parent.right = nodeID;

    fseek(Index, INDEX_HEADER_SIZE + parentID * sizeof(Node), SEEK_SET);

    if (fwrite(&parent, sizeof(Node), 1, Index) != 1)
    {
      fclose(Index);
      return false;
    }
  }

  fclose(Index);

  return true;
}

bool addTableEntry(Book *book, const char *dataName, const char *indexName)
{
  FILE *Table;
  int nodeIDOrDataOffset, header, current;
  int next, title_len, previous;
  int bookOffset, newTitleLen, remaining, newDeleted;

  if (book == NULL || dataName == NULL || indexName == NULL)
    return false;

  if (book->title == NULL)
    return false;

  /* Comprobar si el libro ya existe */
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

  newTitleLen = (int) book->title_len;
  current = header;
  previous = -1;
  bookOffset = -1;

  /* Buscar un registro borrado suficientemente grande */
  while (current != -1)
  {
    fseek(Table, current, SEEK_SET);

    if (fread(&next, sizeof(int), 1, Table) != 1 || fread(&title_len, sizeof(int), 1, Table) != 1)
    {
      fclose(Table);
      return false;
    }

    remaining = title_len - newTitleLen;

    /* Comprobar si cabe el libro y se puede aprovechar el espacio */
    if (remaining == 0 || remaining >= (int)(PK_SIZE + sizeof(int)))
    {
      bookOffset = current;

      /* Si sobra espacio, crear otro registro borrado, para ver si se puede reutilizar el espacio sobrante */
      if (remaining > 0) /* He estado pensando en solo crear otro registro si el espacio es mayor que 9 (4 ID + 4 size + 1 title), pero prefiero hacerlo con cero, porque los pequeños espacios entre 0 y 9 quedarían perdidos para siempre*/ 
      {
        newDeleted = current + PK_SIZE + sizeof(int) + newTitleLen;

        remaining -= PK_SIZE + sizeof(int);

        fseek(Table, newDeleted, SEEK_SET);

        if (fwrite(&next, sizeof(int), 1, Table) != 1 || fwrite(&remaining, sizeof(int), 1, Table) != 1)
        {
          fclose(Table);
          return false;
        }

        next = newDeleted;
      }

      /* Actualizar la lista de borrados */
      if (previous == -1)
        fseek(Table, 0, SEEK_SET);
      else
        fseek(Table, previous, SEEK_SET);

      if (fwrite(&next, sizeof(int), 1, Table) != 1)
      {
        fclose(Table);
        return false;
      }

      break;
    }

    previous = current;
    current = next;
  }

  /* Si no hay espacio disponible, insertar al final*/
  if (bookOffset == -1)
  {
    fseek(Table, 0, SEEK_END);
    bookOffset = ftell(Table);
  }

  /* Escribir el nuevo libro */
  fseek(Table, bookOffset, SEEK_SET);

  if (fwrite(book->book_id, 1, PK_SIZE, Table) != PK_SIZE || fwrite(&newTitleLen, sizeof(int), 1, Table) != 1 ||
      fwrite(book->title, 1, newTitleLen, Table) != newTitleLen)
  {
    fclose(Table);
    return false;
  }

  if (fclose(Table) != 0)
    return false;

  /* Insertar el libro en el indice*/
  return addIndexEntry(book->book_id, bookOffset, indexName);
}