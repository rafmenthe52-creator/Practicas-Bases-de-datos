#include "tester.h"

void checkAddTableEntry(const char *dataName, const char *indexName)
{
  Book book;
  FILE *fp;
  int offset, expected, deleted, next, len;
  struct stat st;

  /* 1) Insert into an empty table */
  remove(dataName);
  remove(indexName);
  createTable(dataName);
  createIndex(indexName);

  memcpy(book.book_id, "ABC1", PK_SIZE);
  book.title = "First book";
  book.title_len = strlen(book.title);

  if (!addTableEntry(&book, dataName, indexName) ||
      !findKey(book.book_id, indexName, &offset) ||
      offset != DATA_HEADER_SIZE)
  {
    fprintf(stderr, "Error in addTableEntry: first insertion\n");
    exit(EXIT_FAILURE);
  }

  /* 2) Insert an existing key */
  if (addTableEntry(&book, dataName, indexName))
  {
    fprintf(stderr, "Error in addTableEntry: duplicate key\n");
    exit(EXIT_FAILURE);
  }

  /* 3) Insert at the end of the file */
  stat(dataName, &st);
  expected = st.st_size;

  memcpy(book.book_id, "ABC2", PK_SIZE);

  if (!addTableEntry(&book, dataName, indexName) ||
      !findKey(book.book_id, indexName, &offset) ||
      offset != expected)
  {
    fprintf(stderr, "Error in addTableEntry: append\n");
    exit(EXIT_FAILURE);
  }

  /* 4) Reuse an entire deleted record */
  createTestFiles(dataName, indexName);

  memcpy(book.book_id, "ABC3", PK_SIZE);
  book.title = b[4].title;
  book.title_len = b[4].title_len;

  if (!addTableEntry(&book, dataName, indexName) ||
      !findKey(book.book_id, indexName, &offset) ||
      offset != a[4].offset)
  {
    fprintf(stderr, "Error in addTableEntry: reuse deleted record\n");
    exit(EXIT_FAILURE);
  }

  fp = fopen(dataName, "rb");
  fread(&deleted, sizeof(int), 1, fp);
  fclose(fp);

  if (deleted != a[8].offset)
  {
    fprintf(stderr, "Error in addTableEntry: deleted header\n");
    exit(EXIT_FAILURE);
  }

  /* 5) Reuse part of a deleted record */
  createTestFiles(dataName, indexName);

  memcpy(book.book_id, "ABC4", PK_SIZE);
  book.title = "X";
  book.title_len = 1;

  if (!addTableEntry(&book, dataName, indexName) ||
      !findKey(book.book_id, indexName, &offset) ||
      offset != a[4].offset)
  {
    fprintf(stderr, "Error in addTableEntry: partial reuse\n");
    exit(EXIT_FAILURE);
  }

  fp = fopen(dataName, "rb");
  fread(&deleted, sizeof(int), 1, fp);
  fseek(fp, deleted, SEEK_SET);
  fread(&next, sizeof(int), 1, fp);
  fread(&len, sizeof(int), 1, fp);
  fclose(fp);

  if (deleted != offset + PK_SIZE + sizeof(int) + 1 ||
      next != a[8].offset ||
      len != (int)b[4].title_len - PK_SIZE - (int)sizeof(int) - 1)
  {
    fprintf(stderr, "Error in addTableEntry: deleted record split\n");
    exit(EXIT_FAILURE);
  }

  printf("* checkAddTableEntry: OK\n");
}