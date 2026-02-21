//
//  main.cpp
//  Migr8r
//
//  Created by Raynald Aubin on 2022-12-18.
/*
 brew install sqlite
 echo 'export PATH="/usr/local/opt/sqlite/bin:$PATH"' >> ~/.zshrc
 export LDFLAGS="-L/usr/local/opt/sqlite/lib"
 export CPPFLAGS="-I/usr/local/opt/sqlite/include"
 g++ -lsqlite3 (other linker flags)
 */

#include <iostream>
#include <stdio.h>
#include <string>
#include <libpq-fe.h>
#include <sqlite3.h>

#ifdef __linux__
const char conString[]{"dbname=mh user=postgres password=PASSWORD_HERE host=mytime port=5432"};
const char db_file[]{"/usr/src/cppbox/sqlite/mh.db"};
#elif __APPLE__
const char conString[]{"dbname=mh user=postgres password=PASSWORD_HERE host=localhost port=5432"};
const char db_file[]{"/Users/aubinr/Documents/sqlite/mh.db"};
#elif _WIN32
// to be tested
#elif _WIN64
// to be tested
#endif

static int callback(void *NotUsed, int argc, char **argv, char **azColName) {
   int i;
   for(i = 0; i<argc; i++) {
      printf("%s = %s\n", azColName[i], argv[i] ? argv[i] : "NULL");
   }
   printf("\n");
   return 0;
}

constexpr const char * sql_drop = "DROP TABLE IF EXISTS temp";
constexpr const char * sql_create = "CREATE TABLE IF NOT EXISTS temp ( a INTEGER PRIMARY KEY ASC, b TEXT, c TEXT )";
constexpr const char * sql_insert = "INSERT INTO temp(b,c) VALUES (?, ?)";





int main(int argc, const char * argv[]) {
    printf("Version of libpq: %d\n", PQlibVersion());
    printf("sqlite3 version: %s\n", sqlite3_libversion());
    printf("sqlite3 source ID: %s\n", sqlite3_sourceid());


    PGconn *conn = PQconnectdb(conString);
    
    if (PQstatus(conn) != CONNECTION_OK) {
      std::cout << "Connection to pq database failed: " << PQerrorMessage(conn)
                << std::endl;
      PQfinish(conn);
      return 1;
    } else {
      std::cout << "Connection to pq database succeed." << std::endl;
    }

    PGresult *res = NULL;
    
    sqlite3 *db = nullptr;              // database
    sqlite3_stmt *stmt = nullptr;       // preparing statement, in this program, for inserts
    char *zErrMsg = 0;
    int rc = 0;
    
    // open or create database
    rc = sqlite3_open(db_file, &db);
    if(rc == SQLITE_OK) {
        std::cout << "SQLite database file open" << std::endl;
    } else {
        std::cout << sqlite3_errstr(rc) << std::endl;
        exit(1);
    }

    rc = sqlite3_exec(db, "DROP TABLE IF EXISTS temp", nullptr, nullptr, &zErrMsg);
    if(rc != SQLITE_OK) {
        fprintf(stderr, "SQLite error: %s\n", zErrMsg);
        sqlite3_free(zErrMsg);
        return 1;
    }
    

    // sqlite3_exec(sqlite3*, const char *sql, sqlite_callback, void *data, char **errmsg)
    rc = sqlite3_exec(db, sql_drop, callback, 0, &zErrMsg);
    if( rc != SQLITE_OK ){
          fprintf(stderr, "SQLite error: %s\n", zErrMsg);
          sqlite3_free(zErrMsg);
       } else {
          fprintf(stdout, "Table dropped successfully\n");
       }
    
    rc = sqlite3_exec(db, sql_create, callback, 0, &zErrMsg);
    if( rc != SQLITE_OK ){
          fprintf(stderr, "SQLite error: %s\n", zErrMsg);
          sqlite3_free(zErrMsg);
       } else {
          fprintf(stdout, "Table created successfully\n");
       }
    
    sqlite3_prepare_v2(db, sql_insert, -1, &stmt, nullptr);
    // int num_params = sqlite3_bind_parameter_count(stmt);
    int colnum = 0;
    sqlite3_bind_text(stmt, ++colnum, "col a", -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, ++colnum, "col b", -1, SQLITE_STATIC);
    sqlite3_step(stmt);
    sqlite3_reset(stmt);
    
    colnum = 0;
    sqlite3_bind_text(stmt, ++colnum, "col a", -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, ++colnum, "col b", -1, SQLITE_STATIC);
    sqlite3_step(stmt);
    sqlite3_reset(stmt);
    
    res = PQexec(conn, "SELECT * FROM contacts;");
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
      std::cout << "Select pq failed: " << PQresultErrorMessage(res) << std::endl;
    } else {
        // TO BE USED TO CONSTRUCT SQLite CREATE TABLE statement
        // SQLite data types: INTEGER, REAL, TEXT, BLOB, NUMERIC
        //    (no date form intrinsic; must use other types for storing dates)
        //  ref:: https://www.sqlite.org/datatype3.html
      std::cout << "Get " << PQntuples(res) << "tuples, each tuple has "
                << PQnfields(res) << "fields" << std::endl;
      // print column name
      for (int i = 0; i < PQnfields(res); i++) {
          std::cout << PQfname(res, i) << "(";
          std::cout << PQftype(res, i) << "=";
          switch (PQftype(res,i)) {
              case 16:
                  std::cout << "NUMERIC"; // BOOLEAN converting to NUMERIC
                  break;
                  
              case 23:
                  std::cout << "INT"; // INT no conversion
                  break;
                  
              case 25:
                  std::cout << "TEXT"; // TEXT no conversion
                  break;
                  
              case 1043:
                  std::cout << "TEXT"; // varchar converting to TEXT
                  break;
                  
              default:
                  std::cout << "????"; // unknown converting to TEXT
                  break;
          }
          std::cout << ")   ";
      }
      std::cout << std::endl;
      // print column values
      for (int i = 0; i < PQntuples(res); i++) {
        for (int j = 0; j < PQnfields(res); j++) {
//          std::cout << PQgetvalue(res, i, j) << "   ";
        }
//        std::cout << std::endl;
      }
    }
    PQclear(res);

    sqlite3_finalize(stmt); // Finalize aka Destroy Prepared Statement

    sqlite3_close(db);
    
    PQfinish(conn);

    
    return 0;
}
