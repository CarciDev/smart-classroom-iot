# TTGO LoRa32 v1 Pin Allocation Analysis for Door Node

## Available Pins
```
36, 39, RST, 34, 35, 14, 12, 13, 15, 02, 00, 04, 25, 21, TXD, RXD, 22, 23, 19, LoRa1, LoRa2, 26, GND, 3.3V, GND, 5V
```

---

## Current Pin Assignments (from DoorNode.h)

### E-Ink Display (Software SPI)
- **GPIO 13** - EPD_MOSI (Data Out)
- **GPIO 4** - EPD_SCK (Clock)
- **GPIO 14** - EPD_DC (Data/Command)
- **GPIO 15** - EPD_CS (Chip Select)
- **GPIO 12** - EPD_RESET (Reset)
- **GPIO 35** - EPD_BUSY (Input-only, status signal)

### RGB LED Status Indicator
- **GPIO 26** - RGB_RED_PIN ⚠️ **CONFLICT WITH LORA_DIO0**
- **GPIO 25** - RGB_GREEN_PIN ✓ Free
- **GPIO 19** - RGB_BLUE_PIN ✓ Free

### Buzzer
- **GPIO 2** - BUZZER_PIN ✓ Free

### RTC (I2C)
- **GPIO 21** - RTC_SDA (I2C Data)
- **GPIO 22** - RTC_SCL (I2C Clock)

### R503 Fingerprint Sensor (UART2)
- **GPIO 23** - FINGERPRINT_RX (RX2)
- **GPIO 0** - FINGERPRINT_TX (TX2) ⚠️ BOOT pin - can cause boot issues

### LoRa Radio (Commented out but reserved)
- GPIO 18 - LORA_CS (commented)
- **GPIO 14** - LORA_RST ⚠️ **CONFLICT WITH EPD_DC**
- **GPIO 26** - LORA_DIO0 ⚠️ **CONFLICT WITH RGB_RED_PIN**
- GPIO 33 - LORA_DIO1 (not exposed on headers)

---

## Pin Status Analysis

### ✅ AVAILABLE PINS (Not currently used)
- **GPIO 36** - Input-only, ADC1_CH0
- **GPIO 39** - Input-only, ADC1_CH3
- **GPIO 34** - Input-only, ADC1_CH6

### ⚠️ INPUT-ONLY PINS (Cannot be used for LED outputs)
- GPIO 36, 39, 34, 35 - Can only read signals, cannot drive LEDs

### 🔴 OCCUPIED PINS
| GPIO | Function | Notes |
|------|----------|-------|
| 0 | Fingerprint TX | BOOT pin - problematic |
| 2 | Buzzer | Available for PWM |
| 4 | E-Ink SCK | Display clock |
| 12 | E-Ink RESET | Display reset |
| 13 | E-Ink MOSI | Display data |
| 14 | E-Ink DC | **CONFLICTS with LORA_RST** |
| 15 | E-Ink CS | Display chip select |
| 19 | RGB Blue | Free for now |
| 21 | RTC SDA | I2C data |
| 22 | RTC SCL | I2C clock |
| 23 | Fingerprint RX | UART receive |
| 25 | RGB Green | Free for now |
| 26 | RGB Red | **CONFLICTS with LORA_DIO0** |
| 35 | E-Ink BUSY | Input-only, OK |

### ⚠️ CRITICAL CONFLICTS

#### 1. GPIO 26 - RGB Red vs LoRa DIO0
**Problem**: GPIO 26 is defined as both:
- `RGB_RED_PIN` (active)
- `LORA_DIO0` (commented out but will conflict when LoRa enabled)

**Impact**: Red LED won't work because GPIO 26 is likely reserved by LoRa hardware

#### 2. GPIO 14 - E-Ink DC vs LoRa RST
**Problem**: GPIO 14 is defined as both:
- `EPD_DC` (active)
- `LORA_RST` (commented out)

**Impact**: If LoRa is enabled, display will break

#### 3. GPIO 0 - Fingerprint TX (BOOT pin)
**Problem**: GPIO 0 is the BOOT button
**Impact**: Cannot upload firmware if fingerprint sensor pulls it LOW during boot

---

## 🎯 RECOMMENDED PIN REASSIGNMENTS

### Option 1: Move RGB Red to GPIO 27
**Problem**: GPIO 27 not in your pin list - might not be exposed

### Option 2: Move RGB Red to GPIO 32
**Problem**: GPIO 32 not in your pin list - might not be exposed

### Option 3: Use GPIO 2 for RGB Red (move Buzzer elsewhere)
- RGB Red: GPIO 2
- Buzzer: Move to... **no free GPIO available!**

### Option 4: **BEST SOLUTION** - Sacrifice a display pin
Since E-Ink updates are slow and infrequent, we could potentially share RESET:
- RGB Red: GPIO 12 (normally EPD_RESET)
- E-Ink RESET: Share with DC (pulse DC LOW during init)

⚠️ This is risky and non-standard

---

## 🔍 TRUE AVAILABLE PINS FOR RGB RED

Looking at your pin list: `36,39,RST,34,35,14,12,13,15,02,00,04,25,21,TXD,RXD,22,23,19,LoRa1,LoRa2,26,GND,3.3V,GND,5V`

**Actually available OUTPUT-capable pins NOT currently used:**
- **TXD (GPIO 1)** - Serial TX, used for USB serial debugging ❌
- **RXD (GPIO 3)** - Serial RX, used for USB serial debugging ❌

**The harsh reality**: There are NO free GPIO pins left for RGB Red LED!

---

## 💡 OPTIMIZED PIN REASSIGNMENT STRATEGY

### Components That CAN Use Input-Only Pins:
1. **E-Ink BUSY (GPIO 35)** ✅ Already using input-only - Perfect!
2. **LoRa DIO0 (interrupt)** ✅ Can move to GPIO 36, 39, or 34 (input-only OK)
3. **LoRa DIO1 (interrupt)** ✅ Can use input-only pins

### Components That NEED Output Pins:
1. **RGB LED (all 3 channels)** ❌ Must have output + PWM
2. **E-Ink Display (MOSI, SCK, DC, CS, RESET)** ❌ Must have output
3. **Buzzer** ❌ Must have output + PWM
4. **Fingerprint Sensor (TX)** ❌ Must have output
5. **RTC (I2C SDA)** ❌ Must be bidirectional (not input-only)

### 🎯 OPTIMAL PIN REASSIGNMENT

**Move LoRa DIO0 from GPIO 26 → GPIO 36 (input-only)**
- LoRa DIO0 is an **interrupt input** - reads signal from LoRa chip
- Input-only pins are PERFECT for interrupts
- Frees GPIO 26 for RGB Red LED! ✅

**Move LoRa DIO1 from GPIO 33 → GPIO 39 (input-only)**
- LoRa DIO1 is also an interrupt input
- GPIO 39 is input-only, perfect for this
- Frees GPIO 33 if we need it later

**Result:**
- RGB Red: GPIO 26 ✅ (freed from LoRa)
- RGB Green: GPIO 25 ✅ (unchanged)
- RGB Blue: GPIO 19 ✅ (unchanged)
- LoRa DIO0: GPIO 36 ✅ (moved to input-only)
- LoRa DIO1: GPIO 39 ✅ (moved to input-only)

---

## ✅ FINAL RECOMMENDED PIN ASSIGNMENTS

### E-Ink Display (Software SPI)
- **GPIO 13** - EPD_MOSI (Data Out)
- **GPIO 4** - EPD_SCK (Clock)
- **GPIO 14** - EPD_DC (Data/Command) ⚠️ Conflicts with LORA_RST
- **GPIO 15** - EPD_CS (Chip Select)
- **GPIO 12** - EPD_RESET (Reset)
- **GPIO 35** - EPD_BUSY (Input-only) ✅

### RGB LED Status Indicator
- **GPIO 26** - RGB_RED_PIN ✅ **FREED FROM LoRa**
- **GPIO 25** - RGB_GREEN_PIN ✅
- **GPIO 19** - RGB_BLUE_PIN ✅

### Buzzer
- **GPIO 2** - BUZZER_PIN ✅

### RTC (I2C)
- **GPIO 21** - RTC_SDA (I2C Data)
- **GPIO 22** - RTC_SCL (I2C Clock)

### R503 Fingerprint Sensor (UART2)
- **GPIO 23** - FINGERPRINT_RX (RX2)
- **GPIO 0** - FINGERPRINT_TX (TX2) ⚠️ BOOT pin

### LoRa Radio (UPDATED)
- **GPIO 18** - LORA_CS (Chip Select)
- **GPIO 34** - LORA_RST (Reset) ✅ **MOVED from GPIO 14**
- **GPIO 36** - LORA_DIO0 (Interrupt) ✅ **MOVED from GPIO 26 to input-only**
- **GPIO 39** - LORA_DIO1 (Interrupt) ✅ **MOVED to input-only**

---

## ⚠️ REMAINING CONFLICT: GPIO 14

**Problem**: GPIO 14 used by both:
- EPD_DC (E-Ink Data/Command) - ACTIVE
- LORA_RST (LoRa Reset) - COMMENTED

**Solution**: Move LORA_RST to GPIO 34 (input-only CAN work for reset)
- Reset pins can be input-only if they have external pullup
- Add 10kΩ pullup resistor from GPIO 34 to 3.3V
- GPIO 34 can pull LOW to reset, resistor pulls HIGH normally

---

## 🎯 IMPLEMENTATION CHANGES NEEDED

### In DoorNode.h:
```cpp
// LoRa Radio - UPDATED PIN ASSIGNMENTS
#define LORA_CS 18
#define LORA_RST 34     // MOVED from 14 (input-only OK with pullup)
#define LORA_DIO0 36    // MOVED from 26 (input-only PERFECT for interrupt)
#define LORA_DIO1 39    // MOVED from 33 (input-only PERFECT for interrupt)
```

### Hardware Requirements:
- **Add 10kΩ pullup resistor**: GPIO 34 → 3.3V (for LoRa RST)
- No other hardware changes needed

---

**Last Updated**: November 18, 2025  
**Status**: ✅ Solution found! Move LoRa pins to input-only GPIOs, free GPIO 26 for RGB Red

