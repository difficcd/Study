#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <curl/curl.h>

struct MemoryStruct {
  char *memory;
  size_t size;
};

static size_t
mem_cb(void *contents, size_t size, size_t nmemb, void *userp)
// recv_bytes 원리랑 비슷함 (cont+size ~ bytes..)
{
  size_t realsize = size * nmemb; // 개수랑 바이트 (char[4] = 1B * 4)
  struct MemoryStruct *mem = (struct MemoryStruct *)userp;

  mem->memory = realloc(mem->memory, mem->size + realsize + 1);
  if(mem->memory == NULL) {
    /* out of memory */
    printf("not enough memory (realloc returned NULL)\n");
    return 0;
  }

  memcpy(&(mem->memory[mem->size]), contents, realsize);
  mem->size += realsize;
  mem->memory[mem->size] = 0; // HTTP:ASCII => string arr

  return realsize;
}

int main(void)
{
  CURL *curl_handle;
  CURLcode res;

  struct MemoryStruct chunk;

  chunk.memory = malloc(1);  /* grown as needed by realloc */
  chunk.size = 0;    /* no data at this point */

  curl_global_init(CURL_GLOBAL_ALL);

  /* init the curl session */
  curl_handle = curl_easy_init();

  /* specify URL to get */
  curl_easy_setopt(curl_handle, CURLOPT_URL,
                   "https://sdevlab.github.io/publications/");

  /* send all data to this function  */
  curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, mem_cb);

  /* we pass our 'chunk' struct to the callback function */
  curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA, (void *)&chunk);

  /* some servers do not like requests that are made without a
     user-agent field, so we provide one */
  curl_easy_setopt(curl_handle, CURLOPT_USERAGENT,
                   "libcurl-agent/1.0");

  /* get it! */
  res = curl_easy_perform(curl_handle);

  /* check for errors */
  if(res != CURLE_OK) {
    fprintf(stderr, "curl_easy_perform() failed: %s\n",
            curl_easy_strerror(res));
  }
  else {
    /*
     * Now, our chunk.memory points to a memory block that is
     * chunk.size bytes big and contains the remote file.
     *
     * Do something nice with it
     */

     /*
        char c = chunk.memory[0]; int i=0;
        int flag = 0;
        while(!flag) {
            i++;
            if(c == 'h') flag = 1;
            c = chunk.memory[i];
            if(c != 't') flag = 0;
            if(chunk.memory[i+1] != 't') flag = 0;
            if(chunk.memory[i+2] != 'p') flag = 0;
            if(chunk.memory[i+3] != 's') flag = 0;
        }
        char * temp = strdup(chunk.memory + i);
        printf("content\n%s", temp);
        char * next = strtok(temp, "\"");
        printf("\n\ncontent\n%s", temp);
    */

    char * t ;
    for(t = strtok(chunk.memory, "\""); i != NULL; t = strtok(NULL, "\"")){
        //
        
    }   
    
    printf("%lu bytes retrieved\n", (long)chunk.size);
  }

  /* cleanup curl stuff */
  curl_easy_cleanup(curl_handle);

  free(chunk.memory);

  /* we are done with libcurl, so clean it up */
  curl_global_cleanup();

  return 0;
}
