#include "RTE_Components.h"
#include CMSIS_device_header

#include <math.h>
#include <stdlib.h>

#define        PI    3.14159265358979f

float sample = 0.0f;
uint64_t n = 0;
float circular_buffer[128];
uint64_t k = 0;
// puntero al buffer activo ( el que se esta llenando. )
float *ActiveBuffer;
//puntero al buffer reserva  ( el que esta listo )
float *BackBuffer ;
float BufferA[128];
float BufferB[128];
uint8_t BufferPtr = 0 ;// indica el buffer activo 
uint64_t currentSample = 0 ;// indice de la muestra actual 
uint8_t data_ready = 0 ; // indica si el buffer activo esta listo 

typedef struct { float mean; float rms;} MeasurementType;
MeasurementType measure = {0.0f, 0.0f};

typedef struct Node {
    MeasurementType data; // promedio , RMS
    struct Node *siguiente;
} 
Node;
Node *primero = NULL;
Node *ultimo  = NULL;
uint32_t queue_count = 0; // numero de nodos 

uint8_t enqueue(MeasurementType medicion) {
    Node *nuevo = (Node*)malloc(sizeof(Node)); // pedir memoria para el nodo 
    if (nuevo == NULL) return 0; // no hubo memoria, aviso que fallo 

    nuevo->data = medicion; // guardar 
    nuevo->siguiente = NULL;

    if (ultimo == NULL) { // vacio 
        primero = ultimo = nuevo;  // primer nodo 

    } else { // el nuevo pasa a ser el ultimo ( primero -> 0 0 0 0 0 <- ultimo, en ultimo se agrega )
        ultimo->siguiente = nuevo;
        ultimo = nuevo;
    }
    queue_count++;
    return 1; // se agrego bien 
}

// saca el nodo mas viejo ( el de adelante )
uint8_t dequeue(MeasurementType *medicion) {
    if (primero == NULL) return 0; // vacia, no hay nada que sacar 

    Node *temp = primero; // me guardo el que se va a ir 

    if (medicion != NULL) {
        *medicion = temp->data; // copio el dato antes de liberar el nodo 
    }

    primero = primero->siguiente; // el segundo pasa a ser el primero 

    if (primero == NULL) { // era el ultimo que quedaba 
        ultimo = NULL;     // hay que limpiar ultimo o queda apuntando a memoria liberada 
    }

    free(temp); // livero memoria 
    queue_count--;
    return 1; 
}

int main() {

    //Buffer initialization
    BufferPtr = 0;
    ActiveBuffer = BufferA;
    BackBuffer = BufferB;
    data_ready = 0;

    SysTick_Config(SystemCoreClock/1000);  
    
    for (;;) {

        if(data_ready){ // esta listo ? 

            float sumP = 0.0f; 
            float sumRMS = 0.0f; 

            for (int i = 0; i < 128; i++) {
                sumP   += BackBuffer[i]; // para promedio 
                sumRMS += BackBuffer[i] * BackBuffer[i]; // para RMS
            }
            measure.mean = sumP / 128.0f; // promedio para ver donde esta centrada 
            measure.rms  = sqrtf(sumRMS / 128.0f); // RMS para ver que tan fuerte es

            data_ready = 0; // reiniciar 

            if (queue_count >= 10) { // ya esta llena ? 
                MeasurementType descartada;
                dequeue(&descartada); // saco la mas vieja para hacer espacio 
            }
            enqueue(measure); // guardo la nueva ( quedan siempre las ultimas 10 )
        }
    }
}

void SysTick_Handler(void){
    sample = cosf(2*PI*100*(n++)*0.001f); // Generacion de muestras (senal sinusoidal)
    //Circular buffer
    circular_buffer[k++%128] = sample;

    // Ping-pong buffer
    ActiveBuffer[currentSample] = sample;
    currentSample++;
    if(currentSample >= 128){
        currentSample = 0;
        data_ready = 1;
        if(BufferPtr == 0){
        BufferPtr = 1;
        ActiveBuffer = BufferB;
        BackBuffer = BufferA;
        } else {
        BufferPtr = 0;
        ActiveBuffer = BufferA;
        BackBuffer = BufferB;
        }
    }

}