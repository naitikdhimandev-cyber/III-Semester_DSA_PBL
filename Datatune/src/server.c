#include <stdio.h>
#include <string.h>
#include <curl/curl.h>
#include "server.h"

static size_t write_data(void *ptr, size_t size, size_t nmemb, FILE *stream) {
    size_t written = fwrite(ptr, size, nmemb, stream);
    return written;
}

int download_file(const char *url, const char *local_path) {
    if (!url || !local_path || strlen(url) == 0 || strlen(local_path) == 0) {
        fprintf(stderr, "download_file: Invalid parameters\n");
        return -1;
    }
    
    CURL *curl;
    FILE *fp;
    CURLcode res;
    curl = curl_easy_init();
    if (curl) {
        fp = fopen(local_path, "wb");
        if (!fp) {
            fprintf(stderr, "download_file: Failed to open file %s\n", local_path);
            curl_easy_cleanup(curl);
            return -1;
        }
        curl_easy_setopt(curl, CURLOPT_URL, url);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_data);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
        res = curl_easy_perform(curl);
        curl_easy_cleanup(curl);
        fclose(fp);
        if (res != CURLE_OK) {
            fprintf(stderr, "download_file: curl error: %s\n", curl_easy_strerror(res));
        }
        return (res == CURLE_OK) ? 0 : -1;
    }
    return -1;
}
