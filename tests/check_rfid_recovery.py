"""Exercise the sketch's RFID decisions with a stub reader; not hardware validation."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
SKETCH = ROOT / "firmware/CFS_RFID_XIAO_C6_TFT/CFS_RFID_XIAO_C6_TFT.ino"
source = SKETCH.read_text()


def section(start, end):
    return source[source.index(start):source.index(end, source.index(start))]


# The firmware fragments below are compiled unchanged. Only I/O and globals
# outside these recovery sections are stubbed; physical SPI is not simulated.
recovery = section("static bool rfidHardwareFault", "\nvoid setup()")
failure = section("static void failRfidPresentation", "\nvoid loop()")
transfer = section("static void sshTask(", "static void setCorsHeaders()")
# RFID recovery deliberately does not change the printer task or wait on it.
assert "if (rawClient && rawClient.connected()) {\n      handleRawRequest(rawClient);\n      continue;" in transfer
assert "rfidResetTransferGate" not in source
health = section("  // Register checks are independent", "  if (previewUntil &&")
scan = section("  // Cooling down after", '  String tapUid = "";')
unsupported = section("  if (piccType !=", "  createKey();")
# Compile only the two early re-selection checks, not authentication or tag writes.
reselect_start = source.index("\n", source.index('    Serial.printf("Default-key auth failed:')) + 1
reselect = source[reselect_start:source.index("    status = (MFRC522::StatusCode)mfrc522.PCD_Authenticate", reselect_start)]

cxx = r'''
#include <cassert>
#include <cstdint>
#include <string>
using byte = unsigned char;
using String = std::string;
enum class RfidAction : uint8_t { Passive, Read, Write };
enum class RfidResetResult : uint8_t { Busy, Failed, Recovered };
static RfidResetResult tryRfidReset(bool manual, bool protocol = false);
static RfidAction rfidAction = RfidAction::Passive;
static String tftTransferMode, heldUid, scanUid, smScanId;
static bool fwUpdateActive, tagHeld, readArmed, readReady, readError;
static unsigned long nextPresenceCheck, previewUntil, tagCooldownUntil;
static uint8_t absentChecks;
static uint32_t now;
static unsigned wakes, halts, cryptoStops, resets, selections;
static constexpr int TFT_CS_PIN = 1, HIGH = 1, SPK_PIN = 1;
static void tone(int, int, int) {}
static uint32_t millis() { return now; }
static void delay(int) {}
static void digitalWrite(int, int) {}
static void drawDisplay() {}
static void noteDisplayActivity() {}
static void screenStatus(const char*) {}
struct Console {
    void println(const char*) {}
    template<typename... Args> void printf(const char*, Args...) {}
} Serial;
struct MFRC522 {
    enum {VersionReg, TxControlReg};
    enum PICC_Type {PICC_TYPE_MIFARE_MINI, PICC_TYPE_MIFARE_1K, PICC_TYPE_MIFARE_4K, PICC_TYPE_UNKNOWN};
    enum StatusCode { STATUS_OK, STATUS_COLLISION, STATUS_TIMEOUT };
    byte version = 0x92, antenna = 3;
    bool present = false;
    bool selects = false;
    struct {byte size = 0;} uid;
    byte PCD_ReadRegister(int reg) { return reg == VersionReg ? version : antenna; }
    void PCD_Reset() { ++resets; }
    void PCD_Init() {}
    void PICC_HaltA() { ++halts; }
    void PCD_StopCrypto1() { ++cryptoStops; }
    bool PICC_IsNewCardPresent() { return present; }
    bool PICC_ReadCardSerial() { ++selections; return selects; }
    StatusCode PICC_WakeupA(byte*, byte*) { ++wakes; return present ? STATUS_OK : STATUS_TIMEOUT; }
} mfrc522;
''' + recovery + failure + '\nstatic void tick() {\n' + health + scan + r'''
  assert(false && "fixture does not model successful RFID I/O");
}
static void reselectForComputedKey() {
''' + reselect + r'''
    assert(false && "fixture only exercises failed re-selection");
}
static void presentUnsupportedTag() {
    const auto piccType = MFRC522::PICC_TYPE_UNKNOWN;
''' + unsupported + r'''
    assert(false && "unsupported tag must not enter authentication");
}
int main() {
    assert(!rfidHasRead && lastRfidRead == 0);
    // No-tag polling, even over several register checks, never consumes an attempt.
    for (now = 2000; now <= 16000; now += 2000) tick();
    assert(!rfidHardwareFault && resets == 0 && selections == 0);
    // An unsupported tag isn't a failed write. Preserve the armed operation
    // and the original early return without treating it as a hardware fault.
    rfidAction = RfidAction::Write;
    assert(tryRfidReset(true) == RfidResetResult::Busy);
    presentUnsupportedTag();
    assert(rfidAction == RfidAction::Write && rfidProtocolErrors == 0 && cryptoStops == 0);
    // Terminal failure cleanup still cancels the arm.
    failRfidPresentation();
    assert(rfidAction == RfidAction::Passive && rfidProtocolErrors == 1 && cryptoStops == 1);
    // Three consecutive bad health checks latch the fault and terminate the armed read.
    mfrc522.version = 0xff;
    rfidAction = RfidAction::Read;
    readArmed = true;
    lastRfidHealthCheck = now;
    lastRfidReset = now;
    now += 2000; tick(); assert(!rfidHardwareFault);
    now += 2000; tick(); assert(!rfidHardwareFault);
    now += 2000; tick();
    assert(rfidHardwareFault && rfidFaultCount == 1 && readReady && readError && !readArmed);
    assert(rfidAction == RfidAction::Passive && resets == 0);
    now += 4000;
    // Respect the existing UI transfer indicator without coupling to the
    // separate raw printer streaming task.
    tftTransferMode = "push"; tick(); assert(resets == 0 && rfidAutoAttempts == 0);
    assert(tryRfidReset(true) == RfidResetResult::Busy);
    tftTransferMode.clear();
    fwUpdateActive = true; tick(); assert(resets == 0);
    assert(tryRfidReset(true) == RfidResetResult::Busy);
    fwUpdateActive = false;
    tick(); assert(resets == 1 && rfidAutoAttempts == 1);
    ++now; tick(); assert(resets == 1);
    now += RFID_RECOVERY_INTERVAL; tick();
    now += RFID_RECOVERY_INTERVAL; tick();
    now += RFID_RECOVERY_INTERVAL; tick();
    assert(resets == 3 && rfidAutoAttempts == 3 && rfidHardwareFault);
    mfrc522.version = 0x92;
    now += RFID_RECOVERY_INTERVAL; tick();
    assert(resets == 3 && rfidAutoAttempts == 3 && rfidHardwareFault);
    // Manual recovery is still available with stale presence and exhausted attempts.
    tagHeld = true; heldUid = "deadbeef"; scanUid = heldUid; smScanId = "abc";
    assert(tryRfidReset(true) == RfidResetResult::Recovered);
    assert(scanUid.empty() && smScanId == "0");
    assert(resets == 4 && !tagHeld && heldUid.empty() && !rfidHardwareFault && rfidAutoAttempts == 0);
    // A transient initial selection miss must not create a held tag or disarm a write.
    const auto priorHalts = halts, priorStops = cryptoStops;
    mfrc522.present = true;
    rfidAction = RfidAction::Write;
    tick();
    assert(!tagHeld && heldUid.empty() && !absentChecks && !nextPresenceCheck && selections == 1);
    assert(rfidAction == RfidAction::Write && !tagCooldownUntil && !rfidProtocolErrors);
    assert(!rfidProtocolRecoveryPending && halts == priorHalts && cryptoStops == priorStops);

    // Re-selection starts with a real held UID. Both transient exits preserve it and the arm.
    tagHeld = true; heldUid = "01020304"; scanUid = heldUid; smScanId = "def"; nextPresenceCheck = now + 300;
    const auto presenceDeadline = nextPresenceCheck;
    for (const bool present : {false, true}) {
        mfrc522.present = present;
        reselectForComputedKey();
        assert(tagHeld && heldUid == "01020304" && nextPresenceCheck == presenceDeadline && !absentChecks);
        assert(rfidAction == RfidAction::Write && !tagCooldownUntil && !rfidProtocolErrors);
        assert(!rfidProtocolRecoveryPending && halts == priorHalts && cryptoStops == priorStops);
        assert(selections == (present ? 2u : 1u));
    }

    // Keep the existing removal check, using the tag already held above.
    now += 3000; tick(); assert(selections == 2);
    mfrc522.present = false;
    for (int i=0; i<4; ++i) { now += 200; tick(); }
    assert(!tagHeld && wakes >= 5);
    assert(scanUid == "01020304" && smScanId == "def");
    // Repeated series with good registers do not permit endless automatic resets.
    for (int i=0; i<4; ++i) {
        for (int j=0; j<3; ++j) failRfidPresentation();
        now += RFID_RECOVERY_INTERVAL;
        tagHeld = true; tick(); assert(rfidProtocolRecoveryCount == unsigned(i));
        tagHeld = false; tick();
    }
    assert(rfidProtocolRecoveryCount == 3 && rfidAutoAttempts == 3 && resets == 7);
    // Timer arithmetic and active cooldown around millis() rollover.
    assert(!rfidRecoveryIntervalElapsed(5, UINT32_MAX - 5, 12));
    assert(rfidRecoveryIntervalElapsed(6, UINT32_MAX - 5, 12));
    now = UINT32_MAX - 1999;
    startRfidCooldown(); assert(tagCooldownUntil == 1);
    now = 0; tick(); assert(tagCooldownUntil == 1);
    now = 1; tick(); assert(tagCooldownUntil == 0);
}
'''

with TemporaryDirectory() as tmp:
    program = Path(tmp) / "test.cpp"
    binary = Path(tmp) / "test"
    program.write_text(cxx)
    run(["g++", "-std=c++11", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function",
         str(program), "-o", str(binary)], check=True)
    run([str(binary)], check=True)
print("RFID recovery state checks passed")
