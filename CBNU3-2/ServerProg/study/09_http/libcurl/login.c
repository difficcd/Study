#include <stdio.h>
#include <string.h>
#include <curl/curl.h>

int main(void)
{
  CURL *curl;
  CURLcode res;

    static const char *postthis = "user=daniel&password=monkey123";

    /* Create the form */
    curl = curl_easy_init();

  if(curl) {
    curl_mime *form = curl_mime_init(curl); // mime = media, image .. standard

    /* Fill in the file upload field */
    curl_mimepart * field = curl_mime_addpart(form);
    curl_mime_name(field, "comments");
    curl_mime_data(field, "com", CURL_ZERO_TERMINATED);

    field = curl_mime_addpart(form);
    curl_mime_name(field, "custemail");
    curl_mime_data(field, "sd@asd", CURL_ZERO_TERMINATED);

    field = curl_mime_addpart(form);
    curl_mime_name(field, "custname");
    curl_mime_data(field, "com", CURL_ZERO_TERMINATED);

    field = curl_mime_addpart(form);
    curl_mime_name(field, "custtel");
    curl_mime_data(field, "com", CURL_ZERO_TERMINATED);

    field = curl_mime_addpart(form);
    curl_mime_name(field, "delivery");
    curl_mime_data(field, "com", CURL_ZERO_TERMINATED);

    field = curl_mime_addpart(form);
    curl_mime_name(field, "size");
    curl_mime_data(field, "com", CURL_ZERO_TERMINATED);

    field = curl_mime_addpart(form);
    curl_mime_name(field, "topping");
    curl_mime_data(field, "com", CURL_ZERO_TERMINATED);


    curl_easy_setopt(curl, CURLOPT_URL,
                     "https://httpbin.org/post");
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_MIMEPOST, form); //POSTFIELDS
    curl_easy_setopt(curl, CURLOPT_COOKIEFILE, ""); /* no file */
    
    res = curl_easy_perform(curl);
    /* Check for errors */
    if(res != CURLE_OK)
      fprintf(stderr, "curl_easy_perform() failed: %s\n",
              curl_easy_strerror(res));
    else {
      /*
       * After the login POST, we have received the new cookies.
       * Switch over to a GET and ask for the login-protected URL.
       */
      curl_easy_setopt(curl, CURLOPT_MIMEPOST, NULL);
      curl_easy_setopt(curl, CURLOPT_URL, "https://httpbin.org/get");
      curl_easy_setopt(curl, CURLOPT_HTTPGET, 1L); /* no more POST */
      res = curl_easy_perform(curl);

      /* Check for errors */
      if(res != CURLE_OK)
        fprintf(stderr, "second curl_easy_perform() failed: %s\n",
                curl_easy_strerror(res));
    }
    /* always cleanup */
    curl_mime_free(form);
    curl_easy_cleanup(curl);
  }
  return 0;
}
