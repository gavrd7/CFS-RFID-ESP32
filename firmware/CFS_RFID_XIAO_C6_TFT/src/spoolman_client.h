#pragma once
#include <esp_http_client.h>
#include <time.h>
#include <atomic>
#include <Preferences.h>
#include <cJSON.h>
#include <esp_random.h>
#include "spoolman_roots.h"

namespace Spoolman {
struct Job {
  String url, payload, response, bearer;
  int status = 502;
  uint32_t started = 0;
  bool oversized = false, removeTag = false;
};
static Job job;
// The web loop owns the job until task creation and again after publication.
static std::atomic<bool> busy{false};
static String ticket;

static bool validBase(const String &base) {
  int start = base.startsWith("https://") ? 8 : base.startsWith("http://") ? 7 : 0;
  if (!start || base.length() <= start || base.length() > 220 ||
      base.endsWith("/") || base.indexOf("..") >= 0) return false;
  bool path = false, port = false;
  for (unsigned i = start; i < base.length(); ++i) {
    char c = base[i];
    if (c == '/') {
      if (i == start || base[i-1] == ':') return false;
      path = true;
    } else if (!path && c == ':' && !port && i > start) {
      port = true;
    } else if (!path && port) {
      if (!isdigit((unsigned char)c)) return false;
    } else if (!isalnum((unsigned char)c) && c != '.' && c != '-' && c != '_') return false;
  }
  return !base.endsWith(":");
}

// Store the base and credential in one NVS value. A legacy record has
// no newline. Neither a valid URL nor a Bearer token can contain one.
static String savedToken;
static bool validToken(const String &base, const String &value) {
  if (!base.startsWith("https://") || !value.length() || value.length() > 512) return false;
  bool padding = false;
  for (unsigned i = 0; i < value.length(); ++i) {
    unsigned char c = value[i];
    if (c == '=' && i) padding = true;
    else if (padding || !c || c > 127 || (!isalnum(c) && !strchr("-._~+/", c))) return false;
  }
  return true;
}

static bool validUid(const String &uid) {
  if (uid.length() != 8 && uid.length() != 14 && uid.length() != 20) return false;
  for (unsigned i = 0; i < uid.length(); ++i)
    if (!isxdigit((unsigned char)uid[i])) return false;
  return true;
}

// Construct API paths here. Never forward an arbitrary method, path or body.
static bool prepare(String base, String op, String uid, String id, const String &latest) {
  if (!validBase(base)) return false;
  job.removeTag = false;
  job.payload = "";
  job.url = base + "/api/v1";
  if (op == "info") job.url += "/info";
  else if (op == "spool" || op == "filament") {
    if (!validUid(uid)) return false;
    job.url += "/" + op + "?tag=" + uid;
    if (op == "spool") job.url += "&allow_archived=true";
    job.url += "&limit=1";
  } else if (op == "getFilament" || op == "preview" || op == "link" || op == "unlink") {
    if (!id.length() || id.length() > 10 || id[0] == '0') return false;
    for (unsigned i = 0; i < id.length(); ++i)
      if (!isdigit((unsigned char)id[i])) return false;
    job.url += String(op == "getFilament" ? "/filament/" : "/spool/") + id;
    if (op == "link" || op == "unlink") {
      if (!validUid(uid) || !uid.equalsIgnoreCase(latest)) return false;
      job.url += "/tag";
      if (op == "unlink") {
        job.url += "/" + uid;
        job.removeTag = true;
        return true;
      }
      job.payload = "{\"uid\":\"" + uid + "\"}";
    }
  } else return false;
  return true;
}

static esp_err_t receive(esp_http_client_event_t *event) {
  if (event->event_id == HTTP_EVENT_ON_DATA && event->data_len > 0) {
    if (job.response.length() + event->data_len > 12288 ||
        !job.response.concat(static_cast<const char *>(event->data), event->data_len)) {
      job.oversized = true;
      return ESP_FAIL;
    }
  }
  return millis() - job.started > 16000 ? ESP_FAIL : ESP_OK;
}

static void fail(const char *reason) {
  job.status = 502;
  job.response = reason;
}

static void perform() {
  if (WiFi.status() != WL_CONNECTED) return fail("Reader Wi-Fi disconnected");
  bool tls = job.url.startsWith("https://");
  if (tls && time(nullptr) < 1704067200) {
    configTime(0, 0, "pool.ntp.org", "time.google.com");
    for (int i = 0; i < 60 && time(nullptr) < 1704067200; ++i)
      vTaskDelay(pdMS_TO_TICKS(100));
    if (time(nullptr) < 1704067200) return fail("Reader clock not synced. Check NTP and retry.");
  }
  esp_http_client_config_t cfg = {};
  cfg.url = job.url.c_str();
  cfg.cert_pem = tls ? smRoots : nullptr;
  cfg.timeout_ms = 6000;
  cfg.disable_auto_redirect = true;
  cfg.max_authorization_retries = -1;
  cfg.event_handler = receive;
  auto client = esp_http_client_init(&cfg);
  if (!client) return fail("Cannot initialise reader HTTP client");
  esp_http_client_set_header(client, "Accept", "application/json");
  if (job.bearer.length()) {
    String header = String("Bearer ") + job.bearer;
    if (!tls || header.length() != 7 + job.bearer.length() ||
        esp_http_client_set_header(client, "Authorization", header.c_str()) != ESP_OK) {
      esp_http_client_cleanup(client);
      return fail("Could not set secure Spoolman credentials");
    }
  }
  if (job.removeTag) esp_http_client_set_method(client, HTTP_METHOD_DELETE);
  if (job.payload.length()) {
    esp_http_client_set_method(client, HTTP_METHOD_POST);
    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_post_field(client, job.payload.c_str(), job.payload.length());
  }
  esp_err_t result = esp_http_client_perform(client);
  int status = esp_http_client_get_status_code(client);
  esp_http_client_cleanup(client);
  if (job.oversized) return fail("Spoolman response too large");
  if (status == 401 || status == 403) {
    job.status = status;
    job.response = status == 403 ? "Spoolman access denied. Check permissions." :
        job.bearer.length() ? "Spoolman rejected the API token." : "Authentication required. Enter a Spoolman API token.";
    return;
  }
  if (result != ESP_OK || status < 100)
    return fail(tls ? "Reader HTTPS failed. Check DNS, certificate and connectivity."
                    : "Reader HTTP failed. Check DNS and connectivity.");
  if (status >= 300 && status < 400) return fail("Use the final server URL without redirects");
  job.status = status;
  if (status >= 400) job.response = "Spoolman HTTP " + String(status);
}

// Only the main loop touches the TFT. The worker publishes a bounded summary.
struct Summary {
  String scan, title, name, color, weight;
};
static Summary screen, pending;
static String savedBase, scheduled, lookupScan, lookupUid;
static uint32_t scheduledAt;
static bool automatic = false, autonomous = false, byFilament = false;
static bool dirty = false;

static String field(cJSON *obj, const char *key) {
  const char *value = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(obj, key));
  return value ? String(value).substring(0, 48) : String();
}

static void summarise() {
  pending = Summary{};
  pending.scan = lookupScan;
  pending.title = "Spoolman";
  pending.name = "Server offline";
  for (;;) {
    if (job.status == 401) pending.name = "Check API token";
    if (job.status == 403) pending.name = "Access denied";
    if (job.status != 200) return;
    cJSON *list = cJSON_Parse(job.response.c_str());
    if (!cJSON_IsArray(list)) {
      cJSON_Delete(list);
      pending.name = "Invalid response";
      return;
    }
    cJSON *row = cJSON_GetArrayItem(list, 0);
    if (!row) {
      cJSON_Delete(list);
      if (byFilament) { pending.name = "Unlinked tag"; return; }
      if (!autonomous) { pending.scan = ""; return; } // UI requests the fallback.
      byFilament = true;
      prepare(savedBase, "filament", lookupUid, "", "");
      job.response = "";
      job.started = millis();
      perform();
      continue;
    }
    cJSON *f = byFilament ? row : cJSON_GetObjectItemCaseSensitive(row, "filament");
    pending.title = byFilament ? "Filament only" :
        cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(row, "archived")) ? "Archived spool" :
        field(cJSON_GetObjectItemCaseSensitive(f, "vendor"), "name");
    if (!pending.title.length()) pending.title = "Spoolman";
    pending.name = field(f, "name");
    if (!pending.name.length()) pending.name = field(f, "material");
    pending.color = field(f, "color_hex").substring(0,6);
    cJSON *grams = cJSON_GetObjectItemCaseSensitive(row, "remaining_weight");
    if (cJSON_IsNumber(grams)) pending.weight = String(grams->valuedouble, 1) + " g";
    cJSON_Delete(list);
    return;
  }
}

static void consume(const String &scan) {
  if (busy.load() || !lookupScan.length()) return;
  if (pending.scan.length() && pending.scan == scan) {
    screen = pending;
    dirty = true;
  }
  lookupScan = "";
  autonomous = false;
}

static void schedule(const String &scan) {
  screen = Summary{};
  dirty = true;
  scheduled = automatic ? scan : String();
  scheduledAt = millis();
}

static void worker(void *) {
  job.started = millis();
  perform();
  if (lookupScan.length()) summarise();
  job.bearer = "";
  busy.store(false);
  vTaskDelete(nullptr);
}

static bool launch(const String &token) {
  job.bearer = token;
  if (job.bearer != token) {
    lookupScan = "";
    autonomous = false;
    return false;
  }
  job.response = "";
  job.oversized = false;
  busy.store(true);
  if (xTaskCreate(worker, "spoolman", 12288, nullptr, 1, nullptr) == pdPASS) return true;
  busy.store(false);
  lookupScan = "";
  autonomous = false;
  return false;
}

static void service(const String &scan, const String &uid, bool passive) {
  consume(scan);
  if (!passive || scan != scheduled) scheduled = "";
  if (!scheduled.length() || busy.load() || millis() - scheduledAt < 1400) return;
  scheduled = "";
  if (!prepare(savedBase, "spool", uid, "", "")) return;
  ticket = "";
  lookupScan = scan;
  lookupUid = uid;
  autonomous = true;
  byFilament = false;
  launch(savedToken);
}

// Search values are encoded as data, never forwarded as query fragments.
static String encode(const String &value) {
  String out;
  const char *hex = "0123456789ABCDEF";
  for (unsigned i = 0; i < value.length(); ++i) {
    uint8_t c = value[i];
    if (isalnum(c)) out += char(c);
    else { out += '%'; out += hex[c >> 4]; out += hex[c & 15]; }
  }
  return out;
}

static bool catalogue(WebServer &web) {
  String base = web.arg("base"), op = web.arg("op");
  if (!validBase(base)) return false;
  job.url = base + "/api/v1/";
  job.payload = "";
  job.removeTag = false;
  if (op == "external") {
    String query = web.arg("q");
    if (!query.length() || query.length() > 180) return false;
    long offset = web.arg("offset").toInt();
    if (offset < 0 || offset > 1000000) return false;
    job.url += "external/filament/search?limit=12&offset=" + String(offset) + "&query=" + encode(query);
    return true;
  }
  if (op == "spoolFields" || op == "filamentFields") {
    job.url += op == "spoolFields" ? "field/spool" : "field/filament";
    return true;
  }
  if (op == "findSpool" || op == "findFilament" || op == "findVendor") {
    String query = web.arg("q");
    int page = web.arg("page").toInt();
    if (query.length() > 128 || page < 0 || page > 9999) return false;
    bool spool = op == "findSpool";
    job.url += spool ? "spool?allow_archived=false&" : op == "findVendor" ? "vendor?" : "filament?";
    if (query.length()) {
      String field = web.arg("field");
      if (spool) job.url += "filament.";
      if (op != "findVendor" && field == "brand") job.url += "vendor.name=";
      else if (op != "findVendor" && field == "material") job.url += "material=";
      else job.url += "name=";
      job.url += encode(query) + "&";
    }
    job.url += "limit=4&offset=" + String(page * 4);
    return true;
  }
  bool spool = op == "newSpool";
  if (!spool && op != "newFilament") return false;
  String data = web.arg("data");
  if (data.length() > 4096) return false;
  cJSON *obj = cJSON_Parse(data.c_str());
  if (!cJSON_IsObject(obj)) { cJSON_Delete(obj); return false; }
  const char *keys = spool ? "|filament_id|initial_weight|remaining_weight|spool_weight|location|lot_nr|price|comment|first_used|last_used|extra|" :
      "|vendor_id|material|name|diameter|density|color_hex|weight|price|article_number|spool_weight|comment|settings_extruder_temp|settings_bed_temp|external_id|multi_color_hexes|multi_color_direction|extra|";
  bool valid = true;
  for (cJSON *p = obj->child; p; p = p->next) {
    String key = p->string;
    if (key.indexOf('|') >= 0 || !strstr(keys, ("|" + key + "|").c_str())) valid = false;
  }
  auto positive = [obj](const char *key) {
    cJSON *p = cJSON_GetObjectItemCaseSensitive(obj,key);
    return cJSON_IsNumber(p) && p->valuedouble > 0;
  };
  valid = valid && (spool ? positive("filament_id") && positive("initial_weight") :
      positive("vendor_id") && positive("diameter") && positive("density"));
  char *clean = valid ? cJSON_PrintUnformatted(obj) : nullptr;
  cJSON_Delete(obj);
  if (!clean) return false;
  job.url += spool ? "spool" : "filament";
  job.payload = clean;
  cJSON_free(clean);
  return job.payload.length() > 0;
}

// Isolated from matdb.json and the printer merge. Replace the complete
// snapshot only after checking the previous revision and staged bytes.
static void profileRoutes(WebServer &web) {
  web.on("/spoolman/profiles", HTTP_GET, [&web]() {
    web.sendHeader("Cache-Control","no-store");
    if (!LittleFS.exists("/spoolman.json")) return web.send(200,"application/json","{\"rev\":\"0\",\"rows\":[]}");
    File f = LittleFS.open("/spoolman.json","r");
    if (!f) return web.send(500,"text/plain","Cannot read profiles");
    web.streamFile(f,"application/json");
    f.close();
  });
  web.on("/spoolman/profiles", HTTP_POST, [&web]() {
    if (web.header("X-Spoolman") != "1") return web.send(403,"text/plain","Reader UI required");
    String data = web.arg("rows");
    if (data.length() > 8192 || !data.startsWith("[") || !data.endsWith("]"))
      return web.send(413,"text/plain","Profile storage limit reached");
    String rev = "0";
    if (LittleFS.exists("/spoolman.json")) {
      File f = LittleFS.open("/spoolman.json","r");
      if (!f || f.readStringUntil(':') != "{\"rev\"") return web.send(500,"text/plain","Cannot read revision");
      f.read();
      rev = f.readStringUntil('"');
      f.close();
    }
    if (web.arg("rev") != rev) return web.send(409,"text/plain","Profiles changed. Reload before saving.");
    String next = String(esp_random(),HEX) + String(esp_random(),HEX);
    String content = "{\"rev\":\"" + next + "\",\"rows\":" + data + "}";
    File f = LittleFS.open("/spoolman.tmp","w");
    bool ok = f && f.print(content) == content.length();
    f.close();
    f = LittleFS.open("/spoolman.tmp","r");
    ok = ok && f && f.readString() == content;
    f.close();
    if (!ok || !LittleFS.rename("/spoolman.tmp","/spoolman.json"))
      return web.send(507,"text/plain","Could not save profiles");
    web.send(200,"text/plain",next);
  });
}

static void install(WebServer &web, String &latest, String &scanId) {
  Preferences prefs;
  if (prefs.begin("spoolman", true)) {
    String cfg = prefs.getString("server", "");
    prefs.end();
    int split = cfg.indexOf('\n');
    String base = split < 0 ? cfg.substring(1) : cfg.substring(1, split);
    String token = split < 0 ? String() : cfg.substring(split + 1);
    if (validBase(base) && (split < 0 || validToken(base, token))) {
      savedBase = base;
      savedToken = token;
      automatic = cfg.startsWith("1") && savedToken == token;
    }
  }
  web.on("/spoolman/settings", HTTP_GET, [&web]() {
    web.sendHeader("Cache-Control", "no-store");
    web.sendHeader("X-Spoolman-Auth", savedToken.length() ? "token" : "none");
    web.send(200, "text/plain", String(automatic ? "1" : "0") + savedBase);
  });
  web.on("/spoolman/settings", HTTP_POST, [&web]() {
    if (web.header("X-Spoolman") != "1") return web.send(403,"text/plain","Reader UI required");
    if (busy.load()) return web.send(429,"text/plain","Reader busy. Try again.");
    String base = web.arg("base");
    bool enable = web.arg("auto") == "1";
    if ((base.length() || enable) && !validBase(base)) return web.send(400,"text/plain","Invalid server");
    String mode = web.arg("auth");
    String token;
    if (mode == "replace") {
      token = web.arg("token");
      if (!validToken(base, token)) return web.send(400,"text/plain","Use HTTPS and a valid API token");
    } else if (mode != "none") {
      if (mode.length() && mode != "keep") return web.send(400,"text/plain","Invalid authentication mode");
      if (savedToken.length() && base != savedBase)
        return web.send(400,"text/plain","Enter a new token or choose None");
      token = savedToken;
      if (token != savedToken) return web.send(503,"text/plain","Reader memory low");
    }
    String cfg = String(enable ? "1" : "0") + base;
    if (cfg.length() != 1 + base.length() ||
        (token.length() && (!cfg.concat('\n') || !cfg.concat(token))))
      return web.send(503,"text/plain","Reader memory low");
    Preferences prefs;
    if (!prefs.begin("spoolman", false)) return web.send(500,"text/plain","Cannot open settings");
    bool ok = prefs.putString("server", cfg) == cfg.length();
    prefs.end();
    if (!ok) return web.send(500,"text/plain","Could not save settings");
    savedBase = base;
    savedToken = token;
    automatic = enable;
    scheduled = "";
    screen = Summary{};
    dirty = true;
    web.send(200,"text/plain","Saved");
  });
  profileRoutes(web);
  const char *headers[] = {"X-Spoolman"};
  web.collectHeaders(headers, 1);
  web.on("/spoolman/request", HTTP_POST, [&web, &latest, &scanId]() {
    if (web.header("X-Spoolman") != "1") return web.send(403, "text/plain", "Reader UI required");
    if (busy.load()) return web.send(429, "text/plain", "Reader busy");
    if ((web.arg("op") == "link" || web.arg("op") == "unlink") && web.arg("scan") != scanId)
      return web.send(412, "text/plain", "Scan changed. Review the latest tag.");
    if (!prepare(web.arg("base"), web.arg("op"), web.arg("uid"), web.arg("id"), latest) && !catalogue(web))
      return web.send(400, "text/plain", "Check server address and latest scan");
    ticket = String(esp_random(), HEX) + String(esp_random(), HEX);
    consume(scanId);
    String op = web.arg("op");
    if ((op == "spool" || op == "filament") && web.arg("scan") == scanId &&
        web.arg("uid").equalsIgnoreCase(latest)) {
      lookupScan = scanId;
      byFilament = op == "filament";
      scheduled = "";
    }
    // Only the connection test accepts a temporary credential. All other
    // requests (including mutations) use the exact saved destination.
    String base = web.arg("base");
    String mode = web.arg("auth");
    String candidate;
    const String *token = &savedToken;
    if (op == "info" && (mode == "replace" || mode == "none")) {
      if (mode == "replace") {
        candidate = web.arg("token");
        if (!validToken(base, candidate)) return web.send(400,"text/plain","Use HTTPS and a valid API token");
      }
      token = &candidate;
    } else if (base != savedBase && savedToken.length()) {
      return web.send(400,"text/plain","Saved token belongs to another server");
    }
    if (!launch(*token)) {
      ticket = "";
      return web.send(503, "text/plain", "Reader memory low");
    }
    web.send(202, "text/plain", ticket);
  });
  web.on("/spoolman/result", HTTP_GET, [&web]() {
    web.sendHeader("Cache-Control", "no-store");
    if (!ticket.length() || web.arg("ticket") != ticket)
      return web.send(404, "text/plain", "Request superseded");
    if (busy.load()) return web.send(202, "text/plain", "");
    web.sendHeader("X-Content-Type-Options", "nosniff");
    web.send(job.status == 202 ? 502 : job.status,
             job.status < 300 ? "application/json" : "text/plain", job.response);
  });
}
} // namespace Spoolman
