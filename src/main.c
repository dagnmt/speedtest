#include<stdio.h>
#include <string.h>
#include <stdlib.h>
#include <cjson/cJSON.h>
#include <curl/curl.h>
#include <getopt.h>

struct curledMemory {
    char *responseOfCurl;
    size_t sizeOfCurl;
};

struct data {
    char country[128];
    char city[128];
    char provider[128];
    char host[256];
    int id;
};

struct download {
    double bytes;
};

static size_t write_callback(char *data, size_t itemsize, size_t nitems, void *userdata){
    size_t bytes = itemsize * nitems;
    struct curledMemory *mem = (struct curledMemory *)userdata;

    char *ptr = realloc(mem->responseOfCurl, mem->sizeOfCurl + bytes + 1);
    if(ptr == NULL){
        return 0;
    }

    mem->responseOfCurl = ptr;
    memcpy(&(mem->responseOfCurl[mem->sizeOfCurl]), data, bytes);
    mem->sizeOfCurl += bytes;
    mem->responseOfCurl[mem->sizeOfCurl] = 0;

    return bytes;
}

static size_t download_callback(void *data, size_t itemsize, size_t nitems, void *userdata) {
    struct download *dow = (struct download *)userdata;
    dow->bytes += itemsize * nitems;
    return itemsize * nitems;
}

double download_test(char *host) {
    CURL *curl;
    curl = curl_easy_init();
    if (curl == NULL) {
        return -1;
    }

    struct download down = {0};
    char url[256];
    snprintf(url, sizeof(url), "http://%s/download?size=100000000", host);

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, download_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &down);
     curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 3L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "curl/speedtest");
    CURLcode result = curl_easy_perform(curl);

    if (result != CURLE_OK) {
        printf("curl failed");
        return -1;
    }

    double elapsed;
    curl_easy_getinfo(curl, CURLINFO_TOTAL_TIME, &elapsed);
    curl_easy_cleanup(curl);

    return (down.bytes * 8.0) / (elapsed * 1000000.0);
}

double upload_test(char *host) {
    CURL *curl;
    curl = curl_easy_init();
    if (curl == NULL){
        return -1;
    } 

    size_t upload_size = 10 * 1024 * 1024;
    char *upload_data = malloc(upload_size);
    if (!upload_data) {
        return -1;
    }

    memset(upload_data, 'A', upload_size);

    char url[256];
    snprintf(url, sizeof(url), "http://%s/upload", host);

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, upload_data);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long)upload_size);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, download_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &(struct download){0});

    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 3L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "curl/speedtest");

    CURLcode result = curl_easy_perform(curl);

    if (result != CURLE_OK) {
        printf("curl failed");
        free(upload_data);
        curl_easy_cleanup(curl);
        return -1;
    }

    double elapsed;
    curl_easy_getinfo(curl, CURLINFO_TOTAL_TIME, &elapsed);

    curl_easy_cleanup(curl);
    free(upload_data);

    if (elapsed == 0) {
        return -1;
    }

    return ((double)upload_size * 8.0) / (elapsed * 1000000.0);
}

struct data *load_data(int *num){
    FILE *fp;
    fp = fopen("data/speedtest_server_list.json", "r");

    if (fp == NULL) {
        printf("File failed to open or was not found.");
        return NULL;
    }

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);

    char *buffer = malloc(size + 1);
    if (buffer == NULL){
        return NULL;
    }
    fread(buffer, 1, size, fp);
    buffer[size] = '\0';
    fclose(fp);

    cJSON *json = cJSON_Parse(buffer);
    free(buffer);
    
    if (json == NULL) {
        printf("JSON parsing failed\n");
        return NULL;
    }

    *num = cJSON_GetArraySize(json);

    struct data *servers = malloc(sizeof(struct data) * (*num));
    
    for (int i = 0; i < *num; i++) {
        cJSON *element = cJSON_GetArrayItem(json, i);

        cJSON *city = cJSON_GetObjectItem(element, "city");
        cJSON *country = cJSON_GetObjectItem(element, "country");
        cJSON *provider = cJSON_GetObjectItem(element, "provider");
        cJSON *host = cJSON_GetObjectItem(element, "host");
        cJSON *id = cJSON_GetObjectItem(element, "id");

        strcpy(servers[i].country, country->valuestring);
        strcpy(servers[i].city, city->valuestring);
        strcpy(servers[i].provider, provider->valuestring);
        strcpy(servers[i].host, host->valuestring);
        servers[i].id = id->valueint;
    }

    cJSON_Delete(json);
    return servers;
}

char *get_location(){
    CURL *curl;
    CURLcode result;
    curl = curl_easy_init();

    if (curl == NULL) {
        printf("init failed");
        return NULL;
    }
    curl_easy_setopt(curl, CURLOPT_URL, "http://ip-api.com/line?fields=country");
    struct curledMemory chunk;
    chunk.responseOfCurl = malloc(1);
    if (chunk.responseOfCurl == NULL) {
        curl_easy_cleanup(curl);
        return NULL;
    }
    chunk.sizeOfCurl = 0;
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &chunk);

    result = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    if(result != CURLE_OK) {
        printf("curl failed");
        free(chunk.responseOfCurl);
        return NULL;
    }

    chunk.responseOfCurl[strcspn(chunk.responseOfCurl, "\n")] = '\0';
    return chunk.responseOfCurl;
}

char *get_server(struct data *servers, int *num, char *location){
    CURL *curl;
    CURLcode result;

    double connectionTime = 0;
    char url[256];
    double best = 999.0;
    int number = 0;

    curl = curl_easy_init();
    if (curl == NULL) {
        printf("init failed");
        return NULL;
    }

    for (int i = 0; i < *num; i++) {
        if (strcmp(location, servers[i].country) == 0) {
            curl_easy_reset(curl);
            
            snprintf(url, sizeof(url), "http://%s", servers[i].host);
            curl_easy_setopt(curl, CURLOPT_URL, url);
            curl_easy_setopt(curl, CURLOPT_TIMEOUT, 3L);
            printf("Checking: %s - ", servers[i].host);
            result = curl_easy_perform(curl);
            if (result == CURLE_OK) {
                curl_easy_getinfo(curl, CURLINFO_CONNECT_TIME, &connectionTime);

                printf("Time: %.4f\n", connectionTime);

                if (connectionTime < best) {
                    best = connectionTime;
                    number = i;
                }

            } else {
                printf("Failed curl\n");
            }
        }
    }

    curl_easy_cleanup(curl);
    return servers[number].host;
}

int main(int argc, char **argv) {

    if (argc == 1) {

        printf("\nProgramos naudojimas: make run ARGS=\"[OPTIONS]\"\n\n");
        
        printf("    -d <host>   Atliekamas parsiuntimo greicio testas\n");
        printf("    -u <host>   Atliekamas issiuntimo greicio testas\n");
        printf("    -b          Atspaudinamas geriausias serveris pagal naudotojo lokacija\n");
        printf("    -l          Atspausdinama vartotojo vietove\n");
        printf("    -a          Atliekamas visas testas automatiskai\n\n");
    
        return 0;
    }

    int opt;
    int best_mode = 0, location_mode = 0, auto_mode = 0;
    char *download_host = NULL, *upload_host = NULL;
    while ((opt = getopt(argc, argv, "d:u:bla")) != -1) {
        switch (opt) {
            case 'd': download_host = optarg; break;
            case 'u': upload_host = optarg; break;
            case 'b': best_mode = 1; break;
            case 'l': location_mode = 1; break;
            case 'a': auto_mode = 1; break;
        }
    }

    int elementNum;
    struct data *servers = load_data(&elementNum);
    if (servers == NULL) {
        return 1;
    }

    CURLcode result = curl_global_init(CURL_GLOBAL_DEFAULT);
    if(result != CURLE_OK) {
        printf("global init failed");
        return 1;
    }

    if (download_host) {
        printf("\nMeasuring download speed... This may take up to 15 seconds.\n");
        double speed = download_test(download_host);
        if (speed < 0) {
            printf("Download testas nepavyko\n");
        } else {
            printf("Download speed: %.2f Mbps\n", speed);
        }
    }
    if (upload_host) {
        printf("\nMeasuring upload speed... This may take up to 15 seconds.\n");
        double speed = upload_test(upload_host);
        if (speed < 0) {
            printf("Upload testas nepavyko\n");
        } else {
            printf("Upload speed: %.2f Mbps\n", speed);
        }
    }
    if (best_mode || location_mode) {
        printf("\nDetecting your location...\n");
        char *location = get_location();
        if (location == NULL) {
            return 1;
        }
        if (best_mode) {
            printf("Location Detected. Finding the best server in %s...\n\n", location);
            char *serv = get_server(servers, &elementNum, location);
            printf("\nBest server for your location in %s is: %s\n\n", location, serv);
        } else {
            printf("Location Detected. You are located in %s\n\n", location);
        }

        free(location);
    }
    if (auto_mode) {
        printf("\nRunning a full auto test...\n\n");
        printf("Detecting your location...\n");

        char *location = get_location();
        printf("Location Detected. Finding the best server in %s...\n\n", location);
        char *serv = get_server(servers, &elementNum, location);
        printf("\nBest server for your location in %s is: %s\n", location, serv);

        printf("\nMeasuring download speed... This may take up to 15 seconds.\n");
        double down = download_test(serv);
        printf("Download speed measured!\n");
        printf("\nMeasuring upload speed... This may take up to 15 seconds.\n");
        double up = upload_test(serv);
        printf("Upload speed measured!\n");

        printf("\n--- Test Results ---\n");
        printf("Your location: %s\n", location);
        printf("Best server: %s\n", serv);
        printf("Download speed: %.2f Mbps\n", down);
        printf("Upload speed: %.2f Mbps\n\n", up);

        free(location);
    }

    curl_global_cleanup();
    free(servers);

    return 0;
}