/* DHT22 (AM2302) decode + dew-point helpers.
 *
 * Shared by STM8 firmware and the PC harness. Integer / fixed-point only.
 * Sensor wire format is °C×10; internal FCU temps are tenths of °F.
 */

#ifndef FCU_DHT22_H
#define FCU_DHT22_H

#ifdef __cplusplus
extern "C" {
#endif

#define DHT22_OK            0u
#define DHT22_ERR_CHECKSUM  1u
#define DHT22_ERR_RANGE     2u

typedef struct {
    unsigned int humid_x10; /* tenths of % RH (552 = 55.2 %) */
    int          temp_tc_x10; /* tenths °C from the sensor (signed) */
    int          temp_tf;   /* tenths °F */
} dht22_sample_t;

/* Decode 5 payload bytes (hum_hi..checksum). Returns DHT22_OK or error. */
unsigned char dht22_decode(const unsigned char bytes[5], dht22_sample_t *out);

/* Assemble 5 bytes from 40 bit values (MSB first). hi_is_one[i]=1 → bit 1. */
void dht22_bits_to_bytes(const unsigned char hi_is_one[40],
                         unsigned char bytes[5]);

/* Tenths °C ↔ tenths °F. */
int dht22_c10_to_tf(int tc_x10);
int dht22_tf_to_c10(int tf);

/* Room dew point, tenths °F. humid_x10 = tenths % RH.
 * Magnus-Tetens; target accuracy ~1 °F. */
int dht22_dewpoint_tf(int temp_tf, unsigned int humid_x10);

#ifdef __cplusplus
}
#endif

#endif /* FCU_DHT22_H */
