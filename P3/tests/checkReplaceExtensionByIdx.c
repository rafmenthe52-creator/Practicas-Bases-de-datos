#include "tester.h"

void checkAddTableEntry(const char *dataName, const char *indexName)
{
  Book book;
  bool result;
  FILE *fp;
  int offset, nodeIDOrDataOffset;
  int deleted, nextDeleted, titleLen;
  int remainingOffset, remainingSize;
  char bookId[PK_SIZE];
  char title[128];
  struct stat st;

  /* 1) Insert a book into an empty table */
  remove(dataName);
  remove(indexName);

  createTable(dataName);
  createIndex(indexName);

  memcpy(book.book_id, "ABC1", PK_SIZE);
  book.title = "First book";
  book.title_len = strlen(book.title);

  result = addTableEntry(&book, dataName, indexName);

  if (!result)
  {
    fprintf(stderr, "Error in addTableEntry, insertion failed\n");
    exit(EXIT_FAILURE);
  }

  findKey(book.book_id, indexName, &nodeIDOrDataOffset);

  if (nodeIDOrDataOffset != DATA_HEADER_SIZE)
  {
    fprintf(stderr, "Error in addTableEntry, incorrect offset\n");
    exit(EXIT_FAILURE);
  }

  /* Check the information stored in the data file */
  fp = fopen(dataName, "rb");

  fseek(fp, DATA_HEADER_SIZE, SEEK_SET);

  fread(bookId, PK_SIZE, 1, fp);
  fread(&titleLen, sizeof(int), 1, fp);
  fread(title, 1, book.title_len, fp);

  fclose(fp);

  if (memcmp(bookId, book.book_id, PK_SIZE) != 0 ||
      titleLen != (int) book.title_len ||
      memcmp(title, book.title, book.title_len) != 0)
  {
    fprintf(stderr, "Error in addTableEntry, incorrect book data\n");
    exit(EXIT_FAILURE);
  }


  /* 2) Insert an existing book, should complain */
  stat(dataName, &st);
  offset = st.st_size;

  result = addTableEntry(&book, dataName, indexName);

  if (result)
  {
    fprintf(stderr, "Error in addTableEntry, inserted existing key\n");
    exit(EXIT_FAILURE);
  }

  stat(dataName, &st);

  if (st.st_size != offset)
  {
    fprintf(stderr, "Error in addTableEntry, file size changed\n");
    exit(EXIT_FAILURE);
  }


  /* 3) Insert a new book by expanding the file */
  memcpy(book.book_id, "ABC2", PK_SIZE);
  book.title = "Second book";
  book.title_len = strlen(book.title);

  result = addTableEntry(&book, dataName, indexName);
  findKey(book.book_id, indexName, &nodeIDOrDataOffset);

  if (!result || nodeIDOrDataOffset != offset)
  {
    fprintf(stderr, "Error in addTableEntry, incorrect insertion at end\n");
    exit(EXIT_FAILURE);
  }


  /* 4) Insert a book using an existing deleted record */
  createTestFiles(dataName, indexName);

  offset = a[4].offset;
  deleted = a[8].offset;

  memcpy(book.book_id, "ABC3", PK_SIZE);
  book.title = b[4].title;
  book.title_len = b[4].title_len;

  result = addTableEntry(&book, dataName, indexName);
  findKey(book.book_id, indexName, &nodeIDOrDataOffset);

  if (!result || nodeIDOrDataOffset != offset)
  {
    fprintf(stderr, "Error in addTableEntry, deleted record not reused\n");
    exit(EXIT_FAILURE);
  }

  fp = fopen(dataName, "rb");
  fread(&nextDeleted, sizeof(int), 1, fp);
  fclose(fp);

  if (nextDeleted != deleted)
  {
    fprintf(stderr, "Error in addTableEntry, first deleted should be %d"
                    " but it is %d\n", deleted, nextDeleted);
    exit(EXIT_FAILURE);
  }


  /* 5) Insert a book using part of a deleted record */
  createTestFiles(dataName, indexName);

  offset = a[4].offset;

  memcpy(book.book_id, "ABC4", PK_SIZE);
  book.title = "X";
  book.title_len = strlen(book.title);

  remainingOffset = offset + PK_SIZE + sizeof(int) + book.title_len;

  remainingSize = (int) b[4].title_len - (int) book.title_len
                  - PK_SIZE - (int) sizeof(int);

  result = addTableEntry(&book, dataName, indexName);
  findKey(book.book_id, indexName, &nodeIDOrDataOffset);

  if (!result || nodeIDOrDataOffset != offset)
  {
    fprintf(stderr, "Error in addTableEntry, partial reuse failed\n");
    exit(EXIT_FAILURE);
  }

  fp = fopen(dataName, "rb");
  fread(&deleted, sizeof(int), 1, fp);

  if (deleted != remainingOffset)
  {
    fprintf(stderr, "Error in addTableEntry, incorrect deleted offset\n");
    fclose(fp);
    exit(EXIT_FAILURE);
  }

  fseek(fp, deleted, SEEK_SET);

  fread(&nextDeleted, sizeof(int), 1, fp);
  fread(&titleLen, sizeof(int), 1, fp);

  fclose(fp);

  if (nextDeleted != a[8].offset)
  {
    fprintf(stderr, "Error in addTableEntry, incorrect deleted chain\n");
    exit(EXIT_FAILURE);
  }

  if (titleLen != remainingSize)
  {
    fprintf(stderr, "Error in addTableEntry, incorrect remaining size\n");
    exit(EXIT_FAILURE);
  }


  /* 6) Insert a book when no deleted record is big enough */
  createTestFiles(dataName, indexName);

  stat(dataName, &st);
  offset = st.st_size;

  memcpy(book.book_id, "ABC5", PK_SIZE);
  book.title = "This title is too long to fit in any deleted record";
  book.title_len = strlen(book.title);

  result = addTableEntry(&book, dataName, indexName);
  findKey(book.book_id, indexName, &nodeIDOrDataOffset);

  if (!result || nodeIDOrDataOffset != offset)
  {
    fprintf(stderr, "Error in addTableEntry, file expansion failed\n");
    exit(EXIT_FAILURE);
  }

  fp = fopen(dataName, "rb");
  fread(&deleted, sizeof(int), 1, fp);
  fclose(fp);

  if (deleted != a[4].offset)
  {
    fprintf(stderr, "Error in addTableEntry, deleted chain modified\n");
    exit(EXIT_FAILURE);
  }

  printf("* checkAddTableEntry: OK\n");
}