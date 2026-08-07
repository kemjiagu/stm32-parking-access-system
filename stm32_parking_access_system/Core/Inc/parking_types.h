/*
 * parking_types.h
 *
 *  Created on: Jul 25, 2026
 *      Author: Kemji Agu
 */
#include <stdbool.h>
#include <stdint.h>

#ifndef INC_PARKING_TYPES_H_
#define INC_PARKING_TYPES_H_

typedef enum
  {
	  access_idle,
	  access_granted,
	  access_denied
  }AccessState;

  typedef struct
  {
  	AccessState access_state;
  	bool car_detected;
  	uint32_t sr04_distance;
  	uint32_t edge_difference;
  }ParkingGate;

  typedef struct
  {
	  uint8_t cars_inside;
	  uint8_t max_capacity;
	  bool lot_full;
  }ParkingLot;


#endif /* INC_PARKING_TYPES_H_ */
