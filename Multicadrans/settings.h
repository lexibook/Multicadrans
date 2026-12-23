#ifndef SETTINGS_H
#define SETTINGS_H

//#define MENUS_EN_ANGLAIS  // langue de départ ; ensuite au choix sur la montre / starting language, then chosen on the watch
#define HEURE_ETE_EUROPE      // heure d'été européenne / European DST (remove outside Europe)

//Weather Settings
//#define CITY_ID "5128581"

//You can also use LAT,LON for your location instead of CITY_ID, but not both
#define LAT "48.85" // votre latitude  / your latitude  (Paris)
#define LON "2.35"  // votre longitude / your longitude
#define VILLE_DEPART "Paris"  // première ville du menu Météo, au même endroit / first city of the Weather menu, same place

#ifdef CITY_ID
    #define OPENWEATHERMAP_URL "http://api.openweathermap.org/data/2.5/weather?id={cityID}&lang={lang}&units={units}&appid={apiKey}" //open weather api using city ID
#else
    #define OPENWEATHERMAP_URL "http://api.openweathermap.org/data/2.5/weather?lat={lat}&lon={lon}&lang={lang}&units={units}&appid={apiKey}" //open weather api using lat lon
#endif

#define OPENWEATHERMAP_APIKEY "VOTRE_CLE" // inutilisé, la météo vient d'Open-Meteo / unused, weather comes from Open-Meteo
#define TEMP_UNIT "metric" //metric = Celsius , imperial = Fahrenheit
#define TEMP_LANG "fr"
#define WEATHER_UPDATE_INTERVAL 30 //must be greater than 5, measured in minutes
//NTP Settings
#define NTP_SERVER "pool.ntp.org"
#define GMT_OFFSET_SEC 3600 // heure d'hiver / winter time offset, in seconds

watchySettings settings{
    #ifdef CITY_ID
        .cityID = CITY_ID,
    #else
        .cityID = "",
        .lat = LAT,
        .lon = LON,
    #endif
    .weatherAPIKey = OPENWEATHERMAP_APIKEY,
    .weatherURL = OPENWEATHERMAP_URL,
    .weatherUnit = TEMP_UNIT,
    .weatherLang = TEMP_LANG,
    .weatherUpdateInterval = WEATHER_UPDATE_INTERVAL,
    .ntpServer = NTP_SERVER,
    .gmtOffset = GMT_OFFSET_SEC,
    .vibrateOClock = true,
};

#endif