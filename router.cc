//
// ETSI de Telecomunicaci�n. Universidad de M�laga
// Titulaci�n: Grado en Ingenier�a Telem�tica
// Asignatura: Redes y Servicios de Telecomuniaci�n 3
// Profesora: Mar�a Carmen Espa�a Boquera
//
// Modelo de router
//

#include <string.h>
#include <omnetpp.h>
#include "paqueteIP_m.h"
#include "paqueteEtiquetado_m.h"

using namespace omnetpp;

/**
 * Clase que simula el comportamiento de un router MPLS
 */


class router : public cSimpleModule
{
private:

    int indice;//�ndice del vector de routers que contiene a este router
    int miDireccion; //Direcci�n propia del router
    int miPrefijo;//Prefijo de la direcci�n/subred del router (3 d�gitos decimales)
    int direccionEspecial;//Direcci�n grupo multicast routers vecinos
    bool tieneSubred;//Indica si el router tiene una subred conectada

    //Tabla de encaminamiento
    int tablaPuertos[10];//Columna de puertos de salida de la tabla de encaminamiento
    int tablaPrefijos[10];//Columna de prefijos de direcci�n de la tabla de encaminamiento
    int tablaMascaras[10];//Columna de m�scaras de la tabla de encaminamiento
    int conversionMascara[9]; //Conversi�n de las m�scaras a n�meros enteros

    //Colas de almacenamiento de paquetes pendientes de enviar.
    //Dos colas por cada puerto: la cola normal (cola) y la cola de alta prioridad (colaP)
      cQueue cola[4];
      cQueue colaP[4];
      int tamanoMaxCola;//Tama�o m�xomo de una cola

      //Tama�os relativos a paquetes (en octetos)
      int tamanoMinDatos;
      int tamanoCabecera;

    /////  VARIABLES PARA MPLS /////

    int listaVecinos[4]; //Para almacenar las direcciones de los routers vecinos
    int numVecinos; //Contador del n�mero de vecinos
    int nuevaEtiqueta; //Variable auxiliar para asignaci�n de etiquetas

    //Tabla LFIB: un vector por cada columna (la misma tabla para todos los puertos de entrada)
    bool LFIBEntradaLSP[30];//Indica si el LSR tiene entrada en ese LSP
    int LFIBFECprefijo[30];
    int LFIBFECmascara[30];
    int LFIBFECservicio[30];
    int LFIBEtiquetaIn[30];
    int LFIBEtiquetaOut[30];
    int LFIBPuertoOut[30];
    int LFIBAccion[30];

    int LFIBNextHop[30];//Se utiliza para ingenier�a del tr�fico

    int siguienteFila; //Siguiente fila vac�a en la tabla

    //MODO INGENIER�A DEL TR�FICO
    bool modoIngenieriaTrafico; //Variable para activaci�n del modo
    int caminos[10][9];//Matriz para almacenar los caminos
    //El primer �ndice es el n�mero del camino y el segundo el orden dentro del camino
    //Ej. el elemento caminos[1,0] contiene el primer router del camino 1
    //Pueden gestionarse 10 caminos de hasta 9 routers
    int numCaminos; //N�mero de caminos definidos
    int caminoFECprefijo[20];//Prefijo FEC correspondiente al camino
    int caminoFECmascara[20];//M�cara FEC correspondiente al camino
    int tipoServicio[20]; //Tipo de servicio asociado al camino
    int numRoutersCamino[20];//N�mero de routers en el camino


    //Vectores y variables de resultados para cada puerto
     cOutVector probabilidadDesbordamiento[4];//Probabilidad de que la cola se desborde en cada puerto
     double contadorDesbordamientoCola[4];
     double contadorIntentoEnvio[4];


  protected:

    virtual void initialize();
    virtual void handleMessage(cMessage *msg);

    virtual const char* obtenerNombre(int puerto);


    //// FUNCIONES GENERALES PARA ENV�O DE PAQUETES ////

     //Funci�n para enviar un paquete por el puerto indicado
     //Si el canal est� ocupado, el paquete se deposita en una cola
     virtual void enviarPaquete(cPacket *pk, int puerto, int servicio);

     //Difusi�n de un paquete (se env�a hacia todos los puertos del router)
     virtual void difundePaquete(paqueteIP *pk);
     //Se aplica solamente a paquetes sin etiquetar

     //Procesamiento de un automensaje cuando un puerto ha quedado libre
     virtual void procesarAutomensajePuerto(cMessage *msg);


    //// FUNCIONES PARA GESTION DE LA TABLA DE ENCAMINAMIENTO ////
    virtual int buscaTablaEncaminamiento(int direccion);
    virtual void cargaTabla();

    /////  FUNCIONES PARA MPLS  /////

    //Consulta de la LFIB
    virtual bool existeFEC(int FECprefijo, int FECmascara, int FECservicio);
    virtual int buscaFEC(int FECprefijo, int FECmascara, int FECservicio);
    virtual int clasificaFEC(int direccion,int servicio);
    virtual bool existeEtiquetaIn(int etq);
    virtual int buscaEtiquetaIn(int etq);
    virtual void imprimirLFIB();


    //Protocolos LDP y RSVP
    virtual void enviarHELLO();
    virtual void enviarMAPPING(int destino, int FECprefijo, int FECmascara);
    virtual void enviarPATH(int FECprefijo, int FECmascara, int FECservicio, int listaLSR[]);
    virtual void enviarRESV(int destino, int FECprefijo, int FECmascara, int FECservicio);

    virtual void procesarHELLO(paqueteIP *pk);
    virtual void procesarMAPPING(paqueteIP *pk);
    virtual void procesarPATH(paqueteIP *pk);
    virtual void procesarRESV(paqueteIP *pk);

    virtual void iniciarLSP(int vecino);
    virtual void iniciarLSPbajoDemanda(int camino);

    //Encaminamiento mediante etiquetas
    virtual void clasificarEtiquetar(paqueteIP *pk, paqueteEtiquetado *pkE);
    virtual void conmutarMedianteEtiqueta(paqueteEtiquetado *pkE);
    virtual void swap(paqueteEtiquetado* pkE);

    //Caminos para ingenier�a del tr�fico
    virtual void cargaCaminos(); //Carga los caminos de los LSP bajo demanda desde el fichero de inicializaci�n

    virtual void finish();

};

Define_Module(router);

///////////////
const char* router::obtenerNombre(int puerto)
//Funci�n para asignar nombres a los vectores de resultados
{
    const char* nombre;
    switch (puerto){
         case 0:
             switch (miPrefijo){
             case 160: nombre = "R160ProbDesbordamientoPto0";
                     break;
             case 161: nombre = "R161ProbDesbordamientoPto0";
                      break;
             case 162: nombre = "R162ProbDesbordamientoPto0";
                      break;
             case 163: nombre = "R163ProbDesbordamientoPto0";
                      break;
             case 164: nombre = "R164ProbDesbordamientoPto0";
                      break;
             case 165: nombre = "R165ProbDesbordamientoPto0";
                       break;
             case 166: nombre = "R166ProbDesbordamientoPto0";
                       break;
             case 167: nombre = "R167ProbDesbordamientoPto0";
                       break;
              }
             break;
         case 1:
             switch (miPrefijo){
              case 160: nombre = "R160ProbDesbordamientoPto1";
                      break;
              case 161: nombre = "R161ProbDesbordamientoPto1";
                       break;
              case 162: nombre = "R162ProbDesbordamientoPto1";
                       break;
              case 163: nombre = "R163ProbDesbordamientoPto1";
                       break;
              case 164: nombre = "R164ProbDesbordamientoPto1";
                       break;
              case 165: nombre = "R165ProbDesbordamientoPto1";
                        break;
              case 166: nombre = "R166ProbDesbordamientoPto1";
                        break;
              case 167: nombre = "R167ProbDesbordamientoPto1";
                        break;
               }
              break;
         case 2:
             switch (miPrefijo){
              case 160: nombre = "R160ProbDesbordamientoPto2";
                      break;
              case 161: nombre = "R161ProbDesbordamientoPto2";
                       break;
              case 162: nombre = "R162ProbDesbordamientoPto2";
                       break;
              case 163: nombre = "R163ProbDesbordamientoPto2";
                       break;
              case 164: nombre = "R164ProbDesbordamientoPto2";
                       break;
              case 165: nombre = "R165ProbDesbordamientoPto2";
                        break;
              case 166: nombre = "R166ProbDesbordamientoPto2";
                        break;
              case 167: nombre = "R167ProbDesbordamientoPto2";
                        break;
               }
              break;
         case 3:
             switch (miPrefijo){
             case 160: nombre = "R160ProbDesbordamientoPto3";
                       break;
              case 161: nombre = "R161ProbDesbordamientoPto3";
                       break;
              case 162: nombre = "R162ProbDesbordamientoPto3";
                       break;
              case 163: nombre = "R163ProbDesbordamientoPto3";
                       break;
              case 164: nombre = "R164ProbDesbordamientoPto3";
                       break;
              case 165: nombre = "R165ProbDesbordamientoPto3";
                        break;
              case 166: nombre = "R166ProbDesbordamientoPto3";
                        break;
              case 167: nombre = "R167ProbDesbordamientoPto3";
                        break;
               }
             break;
      break;
     };
    return  nombre;


}
///////////////

///////////////////////////////////////////////
//Funci�n para enviar un paquete por el puerto indicado
//Si el canal est� ocupado, el paquete se deposita en una cola

void router::enviarPaquete(cPacket *pk, int puerto, int servicio){

contadorIntentoEnvio[puerto]=contadorIntentoEnvio[puerto]+1; //Para obtenci�n de de estad�sticas
bool colaPLlena = false;

 //Antes de enviar el paquete, comprueba si el canal est� ocupado
cChannel *canal = gate("puerto$o",puerto)->getTransmissionChannel();
simtime_t termina = canal->getTransmissionFinishTime();
if (termina <= simTime()){//Canal libre
    //EV << "Env�o inmediato sin cola \n";
    //Enviar el paquete
    send(pk, "puerto$o", puerto);

}else{//Canal ocupado
    if (servicio == 1){//Cola de alta prioridad
    //Depositar el paquete en cola, si la cola no est� llena
        int tamanoCola = colaP[puerto].length();
        if (tamanoCola <= tamanoMaxCola){
            colaP[puerto].insert(pk);
            //EV << "N�mero de paquetes en cola de alta prioridad " << colaP[puerto].length()<< "\n";
        } else colaPLlena = true;
    };//Fin de servicio 1
    if ((servicio == 0) or ((servicio ==1) and colaPLlena)){
        //Depositar el paquete en cola, si la cola no est� llena
                int tamanoCola = cola[puerto].length();

                if (tamanoCola <= tamanoMaxCola){
                    cola[puerto].insert(pk);
                    //EV << "N�mero de paquetes en cola normal " << cola[puerto].length()<< "\n";
                } else
                {
                    delete pk;
                    EV << "DESBORDAMIENTO DE LA COLA\n";
                    EV << "Router con prefijo: " << miPrefijo <<"; puerto: "<< puerto<< "\n";
                    contadorDesbordamientoCola[puerto]=contadorDesbordamientoCola[puerto]+1;
                };


    };  //Fin de servicio 0))
    const char* canal;
    //Programar la lectura para el momento en que el canal quede libre (mediante un automensaje)
    switch (puerto){
                     case 0: canal = "0";
                             break;
                     case 1: canal = "1";
                             break;
                     case 2: canal = "2";
                             break;
                     case 3: canal = "3";
                             break;
                      };

    cMessage *canalLibre = new cMessage(canal);
    scheduleAt(termina, canalLibre);
    }//Fin de canal ocupado


};//Fin de enviarPaquete



//////////// Funci�n para enviar un paquete por todos los puertos del router//////////////////////
void router::difundePaquete(paqueteIP *pk){
// Difusi�n del paquete a todos los puertos
    int numPuertos = par("numPuertos");
    int tipoServicio;
    tipoServicio = pk->getTipoServicio();
    for (int i=0; i<numPuertos; i++){
        paqueteIP *copia = pk->dup();
        enviarPaquete(copia, i, tipoServicio);
    };
    delete pk;
}

////////////////Funci�n que procesa el automensaje generado cuando el canal queda libre /////////////////

void router::procesarAutomensajePuerto(cMessage *msg)
{
       const char* cnl;
       cnl = msg->getName();
       const char* cl0 = "0";
       const char* cl1 = "1";
       const char* cl2 = "2";
       const char* cl3 = "3";

       int puerto;//N�mero de puerto que ha quedado libre


       if (*cnl == *cl0)
          {puerto = 0;}
       else{
           if ( *cnl == *cl1){ puerto = 1;}
           else{
               if ( *cnl == *cl2){ puerto = 2;}
               else{
                   if ( *cnl == *cl3){ puerto = 3;}
                   else{
                      EV << "Error en automensaje\n";
                   }
               }
           }
       };
      //EV << "Puerto libre " << puerto <<"\n";

     //Extraer y enviar el siguiente paquete de la cola

     //Antes de enviar el paquete, comprueba si realmente est� libre
       cChannel *canal = gate("puerto$o", puerto)->getTransmissionChannel();
       simtime_t termina = canal->getTransmissionFinishTime();
       if (termina <= simTime()){//Canal libre
            //Intenta sacar el paquete de la cola de alta prioridad
           int tamanoColaP = colaP[puerto].length();

           if (tamanoColaP > 0){
               cObject *obj = colaP[puerto].pop();
               cPacket *pk = check_and_cast<cPacket *>(obj);
               //Enviar el paquete
                send(pk, "puerto$o", puerto);
           } else //No hay paquetes en la cola de alta prioridad
           {
               int tamanoCola = cola[puerto].length();
               if (tamanoCola > 0){
                   cObject *obj = cola[puerto].pop();
                   cPacket *pk = check_and_cast<cPacket *>(obj);
                   //Enviar el paquete
                    send(pk, "puerto$o", puerto);
               }
           };

           //Si quedan paquetes en la cola, enviar un automensaje para seguir leyendo la cola
           if ( (cola[puerto].length()>0) or (colaP[puerto].length()>0)){
               //Programar la lectura para el momento en que el canal quede libre (mediante un automensaje)
               cChannel *canal = gate("puerto$o", puerto)->getTransmissionChannel();
               simtime_t termina = canal->getTransmissionFinishTime();
               cMessage *canalLibre = new cMessage();
                 canalLibre->setName(cnl);
                 scheduleAt(termina, canalLibre);

           };


         }//Fin de canal libre
       else{//Canal ocupado
       //Programar la lectura para el momento en que el canal quede libre (mediante un automensaje)
            cMessage *canalLibre = new cMessage();
            canalLibre->setName(cnl);
            scheduleAt(termina, canalLibre);
       }//Fin de canal ocupado

       //Despu�s de procesarlo, se borra el automensaje
       delete msg;

};


//FUNCIONES PARA GESTION DE LA TABLA DE ENCAMINAMIENTO

int router::buscaTablaEncaminamiento(int direccion)
{
    //Analiza toda la tabla comparando la direcci�n con prefijo/m�scara
    //Busca la mejor coincidencia (m�scara m�s larga)
    //Devuelve el puerto de salida

   int tamano = par("tamanoTabla");
   int puerto = -1; //Resultado de la b�squeda
    int mejorMascara = -1; // Guarda la longitud de la máscara más larga encontrada

    for (int i = 0; i < tamano; i++)
    {
        int longitudMascara = tablaMascaras[i]; // Extraemos las máscaras de la tablaMascaras
        int mascaraBits = conversionMascara[longitudMascara]; // Obtenemos su valor en entero con la conversion
        int prefijoTabla = tablaPrefijos[i] * 256; // Obtenemos el valor entero del prefijo

        // Aplicamos la máscara tanto a la dirección destino como al prefijo de la tabla
        if ((direccion & mascaraBits) == (prefijoTabla & mascaraBits))
        {
            // Si coincide y la máscara es más larga que la mejor encontrada hasta ahora
            if (longitudMascara > mejorMascara) {
                mejorMascara = longitudMascara;
                puerto = tablaPuertos[i];
            }
        }
    }

    return puerto;
}


void router::cargaTabla(){

    //Carga la tabla de encaminamiento desde el fichero de inicializaci�n
    // y la presenta en pantalla

    //Variables auxiliares para cargar la tabla de encaminameinto desde el fichero de inicializaci�n
     std::string tablaPrefijosStr;
     std::string tablaPuertosStr;
     std::string tablaMascarasStr;

     tablaPrefijosStr = par("tablaPrefijosStr").stdstringValue();
     tablaPuertosStr = par("tablaPuertosStr").stdstringValue();
     tablaMascarasStr = par("tablaMascarasStr").stdstringValue();
     int tamano = par("tamanoTabla");

      //int tamano = sizeof(tablaPuertosStr);//Tama�o de la tabla
      std::string sstr;
      int elemento;

      for (int i=0; i<tamano; i++){
          sstr = tablaPuertosStr.substr(i*2,1);
          elemento = atoi(sstr.c_str());//Conversi�n de String a entero
          tablaPuertos[i] = elemento;
         };


      for (int i=0; i<tamano; i++){
           sstr = tablaPrefijosStr.substr(i*4,3);
           elemento = atoi(sstr.c_str());//Conversi�n de String a entero
           tablaPrefijos[i] = elemento;
          };

      for (int i=0; i<tamano; i++){
              sstr = tablaMascarasStr.substr(i*2,1);
              elemento = atoi(sstr.c_str());//Conversi�n de String a entero
              tablaMascaras[i] = elemento;
             };


        EV << "\n";

        EV << "TABLA DE ENCAMINAMIENTO DEL ROUTER " << miPrefijo << ".0\n";

       for (int i=0; i<tamano; i++){
   EV << "Puerto destino para el prefijo "<< tablaPrefijos[i] << ".0/" << tablaMascaras[i]<<" : " << tablaPuertos[i]<<" \n";

       };
       EV << "\n";


};

////////////////////////////////
/////  FUNCIONES PARA MPLS /////

//CONSULTA DE LA LFIB

bool router::existeEtiquetaIn(int etq)
{
    //Analiza toda la columna-vector de etiquetas de entrada. Devuelve verdadero cuando ya existe en la tabla
    bool existe = false;

    for (int i=0; i<siguienteFila; i++){
        if (LFIBEtiquetaIn[i] == etq)
            existe = true;

    };
    return existe;

}


int router::buscaEtiquetaIn(int etq)
{
    //Analiza toda la columna-vector de etiquetas de entrada, hasta encontrarla.
    //Devuelve el �ndice (fila) en el vector.
    int indice = -1;
    for (int i=0; i<siguienteFila; i++){
    	if (LFIBEtiquetaIn[i] == etq)
    		{
    		indice = i;
    	}
    };
    return indice;

}


bool router::existeFEC(int FECprefijo, int FECmascara, int FECservicio)
{
//Analiza las columnas FEC de la LFIB, hasta encontrarlo. Devuelve verdadero cuando ya existe en la tabla
    bool existe = false;
    for (int i=0; i<siguienteFila; i++){

        if ((LFIBFECprefijo[i] == FECprefijo) and (LFIBFECmascara[i] == FECmascara) and (LFIBFECservicio[i] == FECservicio))
            existe = true;

    };
    return existe;


};

int router::buscaFEC(int FECprefijo,int FECmascara, int FECservicio){
    //Analiza las columnas FEC de la LFIB, hasta encontrar la fila.
    //Devuelve el �ndice (fila) en el vector.
    //Si hay varias coincidencias, se queda con la �ltima
   indice = -1;
    for (int i=0; i<siguienteFila; i++){
        if((LFIBFECprefijo[i] == FECprefijo) && (LFIBFECmascara[i] == FECmascara) && (LFIBFECservicio[i] == FECservicio))
        {
            indice = i;
        }
    };
     return indice;
};

int router::clasificaFEC(int direccion, int servicio)
{
    //Devuelve el �ndice (fila) en la tabla LFIB a la que mejor se ajusta la direcci�n
    //y el tipo de servicio solicitado.
    //Solamente se busca en ls filas que sean entrada de camino LSP.

    //Si no existe FEC para el tipo de servicio de alta prioridad (1);
    //pero s� hay un FEC igual, aunque de baja prioridad ,
    //entonces se toma el de baja prioridad (0)


   //Nota: En la tabla LFIB el FECprefijo se guarda como valor de 3 d�gitos decimales
   //y se convierte al valor de tipo int multiplicando *256
   //La m�scara tambi�n debe convertirse mediante la tabla conversionMascara


   int fila = -1;
   int mascaraAnt = -1;
   int coincidencias = 0;

   for (int i=0; i<siguienteFila; i++){
       if (LFIBEntradaLSP[i]){
         int prefijo = LFIBFECprefijo[i] * 256;
         int mascara = conversionMascara[LFIBFECmascara[i]];

         if((LFIBFECservicio[i] == servicio) && ((direccion & mascara) == (prefijo & mascara))){
        	 coincidencias++;
        	 if (LFIBFECmascara[i] >= mascaraAnt){
        		 mascaraAnt = LFIBFECmascara[i];
        		 fila = i;
        	 }
         }

       };
    };//Fin de for))
    if ((servicio == 1) and (coincidencias == 0)){//No encontrada. Probar con servicio = 0
        for (int i=0; i<siguienteFila; i++){
            if (LFIBEntradaLSP[i]){
            //COMPLETAR
              int mascara = conversionMascara[LFIBFECmascara[i]];
              int prefijo = LFIBFECprefijo[i] * 256;

              if((LFIBFECservicio[i] == 0) && ((direccion & mascara) == (prefijo & mascara))){
            	  if(LFIBFECmascara[i] >= mascaraAnt){
            		  mascaraAnt = LFIBFECmascara[i];
            		  fila = i;
            	  }
              }
              };
        };//Fin de for
    };//Fin de 0 coincidencias

    return fila;


};

/////////////////////////////////////////////////////////////////////

void router::imprimirLFIB(){

//Imprime por pantalla la tabla LFIB del router


 EV << "----------------------------------------\n";
 EV << "VECINOS del router: " <<  miPrefijo  <<"\n";
 for (int i=0; i< numVecinos; i++){

     EV << "Vecino : " << listaVecinos[i]/256<<"\n";
 };

 EV << "----------------------------------------\n";
 EV << "TABLA LFIB del router: " <<  miPrefijo <<"\n";
 EV << "----------------------------------------\n";
 for (int i=0; i<siguienteFila; i++){
     const char* entradaStr;
             switch (LFIBEntradaLSP[i]){
                  case 0:
                     entradaStr ="FALSE";
                     break;
                  case 1:
                     entradaStr = "TRUE";
                     break;

                 };
     EV << "Entrada a LSP = " << entradaStr <<"\n";
     EV << "FECprefijo = " << LFIBFECprefijo[i] <<  "\n";
     EV << "FECmascara = " << LFIBFECmascara[i] <<  "\n";
     EV << "FECservicio = " << LFIBFECservicio[i] <<  "\n";
     EV << "EtiquetaIn = " << LFIBEtiquetaIn[i] <<"\n";
     EV << "EtiquetaOut = " << LFIBEtiquetaOut[i] <<"\n";
     EV << "PuertoOut = " << LFIBPuertoOut[i] <<"\n";
     EV << "NextHop = " << LFIBNextHop[i] <<"\n";

     const char* accionStr;
         switch (LFIBAccion[i]){
              case 0:
                 accionStr ="SWAP";
                 break;
              case 1:
                 accionStr = "POP";
                 break;

             };
     EV << "Accion = " << accionStr <<"\n";
     EV << "----------------------------------------\n";
     EV << "\n";

 };

};
/////////////////////////////
///////PROTOCOLO LDP ////////
////////////////////////////


////////// ENV�O DE HELLO A TODOS LOS PUERTOS DEL ROUTER ////////////////////
void router::enviarHELLO(){

//El router env�a un paquete HELLO por multidifusi�n a todos sus vecinos

//Creaci�n del paquete base
    paqueteIP *pk = new paqueteIP("paqueteIP");
//Establecer la direcci�n origen del paquete
    //COMPLETAR
    pk->setSrcAddr(miDireccion); // Cogemos la direcci�n del router actual
//Establecer la direcci�n destino del paquete
    //COMPLETAR con la direcci�n especial de multicast
    pk->setDestAddr(direccionEspecial); // Multicast a todos los routers vecinos
//Indicar el tipo de servicio (sin prioridad)
    //COMPLETAR
    pk->setTipoServicio(0); // 0 = No prioridad

//Indicar el tipo de paquete
    //COMPLETAR
    pk->setTipoPaquete(1); // Establecemos el paquete a 1=HELLO

//A�adir tama�o al mensaje, mediante encapsulado de un cuerpo
    int tamano = tamanoMinDatos + tamanoCabecera;
    tamano = tamano*8; //Paso de octetos a bits
    cPacket *cuerpo = new cPacket("datos", 0, tamano);
    //A�adir el cuerpo
    pk->encapsulate(cuerpo);

 //Difundir el paquete a trav�s de todos los puertos
    difundePaquete(pk);
};


////////// ENV�O DE MAPPING  //////////////////////////////////
void router::enviarMAPPING(int destino, int FECprefijo,int FECmascara){

  //Se env�a un paquete MAPPING para la FEC indicada al destino
    //Creaci�n del paquete base
    paqueteIP *pk = new paqueteIP("paqueteIP");
    //Establecer la direcci�n origen del paquete
    pk->setSrcAddr(miDireccion);

    //Establecer la direcci�n destino del paquete
    pk->setDestAddr(destino); //

    pk->setTipoServicio(0); // No Prioridad
    //COMPLETAR con el campo tipoServicio (baja prioridad)

    //Indicar el tipo de paquete (MAPPING)
    pk->setTipoPaquete(2); // 2 = MAPPING

     //A�adir los campos espec�ficos para el mensaje MAPPING
    pk->setFECprefijo(FECprefijo);
    pk->setFECmascara(FECmascara);
    //COMPLETAR con los campo FEC prefijo y m�scara)

      //Consultar la tabla LFIB para obtener el valor de la etiqueta y a�adirla al paquete
    int i = buscaFEC(FECprefijo, FECmascara, 0);
    pk->setEtiquetaElegida(LFIBEtiquetaIn[i]);


     //A�adir tama�o al mensaje, mediante encapsulado de un cuerpo
      int tamano = tamanoMinDatos + tamanoCabecera;
      tamano = tamano*8; //Paso de octetos a bits
      cPacket *cuerpo = new cPacket("datos", 0, tamano);
      //COMPLETAR a�adiendo el cuerpo

      pk->encapsulate(cuerpo);

     //Enviar el paquete al destino consultando la tabla de encaminamiento

       //Buscar el puerto de salida consultando en la tabla
      int puertoSalida;
      puertoSalida = buscaTablaEncaminamiento(destino);

      //Enviar el paquete
      //COMPLETAR utilizando la funci�n espec�fica (env�o de baja prioridad)
      enviarPaquete(pk, puertoSalida, pk->getTipoServicio());

};
/////////////////////////
/////// PROCESAMIENTO DE HELLO /////////////////////////

void router::procesarHELLO(paqueteIP *pk){
    //Obtener la direcci�n origen del paquete
    int origen;
    origen = pk->getSrcAddr();

    //Cumplimentar la lista de vecinos, a�adiendo el nuevo vecino
    //COMPLETAR listaVecinos[numVecinos]= ...
    listaVecinos[numVecinos] = origen;

    numVecinos = numVecinos + 1;

    //En el caso de que el router d� servicio a una subred:
    //Inicia los bindings relativos al nuevo vecino y se los env�a
    //Los BINDIGS los inicia siempre el router final del camino LSP
    //Puesto que cada router s�lo es final para una subred,
    //�nicamente inicia bindings para la FEC con prefijo igual al de la subred propia
    //Binding independiente del puerto de entrada

    if (tieneSubred){
         iniciarLSP(origen);
    };

       delete pk;
}//Fin de procesar HELLO

///////////////////////////////////
void router::iniciarLSP(int vecino){
    //Funci�n que incia la creaci�n de un LSP para la subred a la que da servicio el router
    //Comprueba si ya existe el FEC propio

     //El servicio por defecto es 0 y la m�scara por defecto es 8
     if (!existeFEC(miPrefijo, 8, 0)){
     //Puesto que no existe todav�a, debe seleccionar una nueva etiqueta de entrada y crear la fila en la tabla LFIB

         //// CREACI�N DE LA FILA EN LA TABLA LFIB PARA LA FEC PROPIA ///////


         //COMPLETAR las filas de la tabla LFIB
         //LFIBFECprefijo[siguienteFila] = ...
    	 LFIBFECprefijo[siguienteFila] = miPrefijo;
         //LFIBFECmascara[siguienteFila] = ...
    	 LFIBFECmascara[siguienteFila] = 8;
         //LFIBFECservicio[siguienteFila] = ...;//Valor por defecto
    	 LFIBFECservicio[siguienteFila] = 0;
         //LFIBAccion[siguienteFila] = ...;//Salida del LSP
    	 LFIBAccion[siguienteFila] = 1;
         //LFIBEntradaLSP[siguienteFila] = ...;//Salida del LSP
    	 LFIBEntradaLSP[siguienteFila] = false;

         //Seleccionar la etiqueta de entrada

         nuevaEtiqueta = nuevaEtiqueta + 1; //�nica condici�n: que no est� ya asignada

         //Anotar las etiquetas en la LFIB
         //COMPLETAR anotando en la tabla LFIB las etiquetas
         //LFIBEtiquetaIn[siguienteFila] = ...
         LFIBEtiquetaIn[siguienteFila] = nuevaEtiqueta;
         //LFIBEtiquetaOut[siguienteFila] = ...
         LFIBEtiquetaOut[siguienteFila] = 0;


         //Buscar el puerto de salida consultando en la tabla de encaminamiento y anotarlo en la LFIB
         //COMPLETAR
         LFIBPuertoOut[siguienteFila] = buscaTablaEncaminamiento(miDireccion); //Revisar
         //LFIBPuertoOut[siguienteFila] = ...


         siguienteFila = siguienteFila + 1; //Paso a la siguiente fila de la tabla LFIB


     }; //Fin de crear la nueva entrada en la tabla LFIB

      //Propagaci�n del binding: Env�a MAPPING al nuevo vecino

         enviarMAPPING(vecino, miPrefijo, 8);


}

/////// PROCESAMIENTO DE MAPPING /////////////////////////

void router::procesarMAPPING(paqueteIP *pk){

       int indiceLFIB;//Indice para b�squeda en la tabla LFIB

      //Averigua el puerto desde el cual se recibi� el paquete
      cGate * gateIn = pk -> getArrivalGate();
      int puertoIn = gateIn -> getIndex();

      //Obtener la direcci�n origen del paquete
       int origen;
       //COMPLETAR origen =...
       origen = pk->getSrcAddr();

      //Leer los datos de FEC recibidos
       int FECprefijoRecibido;
       int FECmascaraRecibido;
       //COMPLETAR FECprefijoRecibido = ...
       //COMPLETAR FECmacaraRecibido = ...
       FECprefijoRecibido = pk->getFECprefijo();
       FECmascaraRecibido = pk->getFECmascara();

      //Debe comprobarse si ya existe una entrada para esa FEC

      if (existeFEC(FECprefijoRecibido, FECmascaraRecibido, 0)){
          //// YA EXISTE EL FEC ///
          //Buscar el �ndice de la FEC en la LFIB
          //COMPLETAR indiceLFIB = ...
          indiceLFIB = buscaFEC(FECprefijoRecibido, FECmascaraRecibido, 0); // 0 = sin prioridad


          //Puesto que ya existe una entrada en la LFIB para ese FEC, debe elegir entre el nuevo binding o el viejo
          //Se queda con el nuevo si lleg� por el puerto que conduce al camino m�s corto para esa FEC

          //Buscar en la tabla de encaminamiento el puerto hacia el camino m�s corto para esa FEC
          //compararlo con el puerto de recepci�n del MAPPING

          int puerto;//Puerto hacia el camino m�s corto
          //COMPLETAR puerto =...
          puerto = buscaTablaEncaminamiento(FECprefijoRecibido * 256);

          if (puertoIn == puerto)//Lleg� por el camino m�s corto
          {
               //Se queda con el nuevo binding y lo propaga
               //COMPLETAR
               //LFIBEtiquetaOut[indiceLFIB] = ...
               //LFIBPuertoOut[indiceLFIB] = ...
              LFIBEtiquetaOut[indiceLFIB] = pk->getEtiquetaElegida();
              LFIBPuertoOut[indiceLFIB] = puertoIn;

              //Propagaci�n del BINDING a todos los vecinos excepto aqu�l del cual se recibi� MAPPING

                for (int i=0; i< numVecinos; i++){
                   if (listaVecinos [i]!= origen){
                       enviarMAPPING(listaVecinos [i], FECprefijoRecibido, FECmascaraRecibido);

                  };//Fin de if lista de vecinos

                };//Fin de for para la propagaci�n del binding

          }; //Fin de lleg� por el camino m�s corto
       } //Fin de ya existe una entrada

      else{
          //// TODAV�A NO EXISTE EL FEC ///

          //Puesto que no existe todav�a la entrada para esa FEC, debe a�adirla a la tabla LFIB

          //Elige la nueva etiqueta
          nuevaEtiqueta = nuevaEtiqueta + 1; //�nica condici�n: que no est� ya asignada

          //COMPLETAR los campos de la tabla LFIB
          //LFIBFECprefijo[siguienteFila] = ...
          LFIBFECprefijo[siguienteFila] = pk->getFECprefijo();
          //LFIBFECmascara[siguienteFila] = ...
          LFIBFECmascara[siguienteFila] = pk->getFECmascara();
          //LFIBFECservicio[siguienteFila] = ...(Valor por defecto)
          LFIBFECservicio[siguienteFila] = 0;
          //LFIBEtiquetaIn[siguienteFila] = ...
          LFIBEtiquetaIn[siguienteFila] = nuevaEtiqueta;
          //LFIBEtiquetaOut[siguienteFila] = ...
          LFIBEtiquetaOut[siguienteFila] = pk->getEtiquetaElegida();
          //LFIBPuertoOut[siguienteFila] = ...
          LFIBPuertoOut[siguienteFila] = puertoIn;
          //LFIBAccion[siguienteFila] = ...
          LFIBAccion[siguienteFila] = 0;


          if (tieneSubred){
              LFIBEntradaLSP[siguienteFila] = true;
          }else{//Router de tr�nsito, sin subred que env�e paquetes
              LFIBEntradaLSP[siguienteFila] = false;
          };

          siguienteFila = siguienteFila + 1; //Paso a la siguiente fila de la tabla LFIB


          //Debe propagarse al resto de vecinos, excepto de d�nde lleg�
          for (int i=0; i< numVecinos; i++){
              if (listaVecinos[i]!= origen){
                  enviarMAPPING(listaVecinos[i], FECprefijoRecibido, FECmascaraRecibido);

              };
          };//Fin de iteraci�n en n�mero de vecinos


      };//Fin de no existe FEC
 delete pk;


};//Fin de procesar MAPPING

////////////////////////////////////////////
///////   INGENIER�A DEL TR�FICO     ///////
////////////////////////////////////////////
void router::cargaCaminos(){

    //Carga los caminos LSP bajo demmanda desde el fichero de inicializaci�n

        numCaminos = getParentModule()-> par("numCaminos");
        EV <<" Router con prefijo = " << miPrefijo <<"\n";
        EV <<" N�mero de caminos = " << numCaminos <<"\n";

         //Variable auxiliar para cargar los caminos desde el fichero de inicializaci�n
         std::string caminosStr;
         caminosStr = getParentModule()-> par("caminosStr").stdstringValue();
         EV <<" Caminos = " << caminosStr <<"\n";
          std::string sstr;


     //Para cada uno de los caminos lee la lista de LSR y la FEC

           int siguiente = 0; //Siguiente elemento del String
           for (int i=0; i<numCaminos; i++){
               numRoutersCamino[i] = 0;
               sstr = caminosStr.substr(siguiente,1);
               int j = 0; //orden en la lista del camino
               while(caminosStr.substr(siguiente,1) != "("){
                   sstr = caminosStr.substr(siguiente,3);
                   caminos[i][j] = atoi(sstr.c_str()) * 256;//Conversi�n a la direcci�n del router
                   j=j+1;
                   numRoutersCamino[i] = numRoutersCamino[i] + 1;
                   siguiente = siguiente + 4; //Paso al valor siguiente
               };
               siguiente = siguiente + 1;
               sstr = caminosStr.substr(siguiente,3);

               caminoFECprefijo[i] = atoi(sstr.c_str());//Conversi�n de String a entero
               sstr = caminosStr.substr(siguiente+4,1);
               caminoFECmascara[i] = atoi(sstr.c_str());
              // EV <<" FEC = " << caminoFECprefijo[i]<<"/" << caminoFECmascara[i]<<"\n";
               siguiente = siguiente + 7;
              };

           //Carga los c�digos de servicio asociados a cada camino
            //Variable auxiliar para cargar los servicios desde el fichero de inicializaci�n
             std::string serviciosStr;
             serviciosStr = getParentModule()-> par("serviciosStr").stdstringValue();
             EV <<" Servicio = " << serviciosStr <<"\n";
             for (int i=0; i<numCaminos; i++){
                 sstr = serviciosStr.substr(i*2,1);
                 tipoServicio[i] = atoi(sstr.c_str());

             };
           //Impresi�n por pantalla
             EV << "\n";
             EV << "CAMINOS LSP BAJO DEMANDA \n";

            for (int i=0; i<numCaminos; i++){
                EV << "Camino para la FEC "<< caminoFECprefijo[i]<< "/"<< caminoFECmascara[i]<< "\n";
                EV << "Tipo de servicio = "<< tipoServicio[i] << "\n";
                for (int j=0; j<numRoutersCamino[i]; j++){
                    EV << "Direcci�n del router "<< caminos[i][j] << "\n";
                    EV << "Prefijo de direcci�n del router "<< caminos[i][j]/256 << "\n";
                    int dir = (caminos[i][j]);
                    dir = dir & 255;
                    EV << "Parte de equipo de la direcci�n "<< dir << "\n";
                };
                EV << "_______________________\n";
            };



};//Fin de carga de caminos

/////////   ENV�O DE UN MENSAJE PATH ///////////////////

void router::enviarPATH(int FECprefijo, int FECmascara, int FECservicio, int listaLSR[]){
//ESTA FUNCI�N SOLAMENTE SE UTILIZA EN LA TERCERA PARTE (INGENIER�A DEL TR�FICO)

    //Creaci�n del paquete base
     paqueteIP *pk = new paqueteIP("paqueteIP");

     //Establecer la direcci�n origen del paquete
     //COMPLETAR EN MODO INGENIERIA DEL TR�FICO


     //Indicar el tipo de paquete
     //COMPLETAR EN MODO INGENIER�A DEL TR�FICO


      //Indicar el tipo de servicio (sin prioridad)
      //COMPLETAR EN MODO INGENIER�A DEL TR�FICO


     //Establecer la direcci�n destino del paquete
     int destino;
     //COMPLETAR EN MODO INGENIER�A DEL TR�FICO

     //A�adir los campos espec�ficos para el mensaje PATH
     //COMPLETAR EN MODO INGENIER�A DEL TR�FICO estableciendo los campos FEC prefijo, m�scara y servicio


      //Establecer el campo camino
      int siguiente = 0;
      while(listaLSR[siguiente] != 0){
          pk->setCamino(siguiente,listaLSR[siguiente]);
          siguiente = siguiente +1;
      };
      pk->setCamino(siguiente,0);

      //A�adir tama�o al mensaje, mediante encapsulado de un cuerpo
       int tamano = tamanoMinDatos + tamanoCabecera;
       tamano = tamano*8; //Paso de octetos a bits
       cPacket *cuerpo = new cPacket("datos", 0, tamano);
       //COMPLETAR EN MODO INGENIER�A DEL TR�FICO a�adiendo el cuerpo


      //Enviar el paquete consultando la tabla de encaminamiento
       //Buscar el puerto de salida consultando en la tabla
       int puertoSalida;
       //COMPLETAR EN MODO INGENIER�A DEL TR�FICO puertoSalida =...

        //Enviar el paquete
       //COMPLETAR EN MODO INGENIER�A DEL TR�FICO utilizando la funci�n espec�fica


}

///////////////////////////////
// Funci�n para Ingenier�a del tr�fico

void router::iniciarLSPbajoDemanda(int camino){
       LFIBFECprefijo[siguienteFila] = caminoFECprefijo[camino];
       LFIBFECmascara[siguienteFila] = caminoFECmascara[camino];
       LFIBFECservicio[siguienteFila] = tipoServicio[camino];
       LFIBEntradaLSP[siguienteFila] = true;

       LFIBNextHop[siguienteFila] = miDireccion;

       //Comprobar si ya existe otro camino para esa FEC
       bool existe = existeFEC(LFIBFECprefijo[siguienteFila], LFIBFECmascara[siguienteFila],LFIBFECservicio[siguienteFila]);
       //Se dar� preferencia al nuevo camino
       if (existe){
           int fila = buscaFEC(LFIBFECprefijo[siguienteFila], LFIBFECmascara[siguienteFila],LFIBFECservicio[siguienteFila]);
           LFIBEntradaLSP[fila] = false;
       };
       siguienteFila = siguienteFila + 1;

       //Preparar el elemento camino
       int listaLSR[8];
       for (int i = 0; i < numRoutersCamino[camino]-1; i++)
       {
           listaLSR[i] = caminos[camino][i+1];
           listaLSR[i+1] = 0;
       };

       //Enviar PATH
       enviarPATH(caminoFECprefijo[camino],caminoFECmascara[camino],tipoServicio[camino], listaLSR);


};//Fin de iniciarLSPbajoDemanda



////// PROCESAMIENTO DE PATH //////////////
void router::procesarPATH(paqueteIP *pk){
 // ESTA FUNCI�N SOLAMENTE SE UTILIZA EN LA TERCERA PARTE (INGENIER�A DEL TR�FICO)
    //Obtener la direcci�n origen del paquete
    int origen;
    //COMPLETAR EN MODO INGENIER�A DEL TR�FICO origen =...

    //Obtener el prefijo/mascara FEC
    int FECprefijoRecibido;
    int FECmascaraRecibido;
    //COMPLETAR EN MODO INGENIER�A DEL TR�FICO
    //FECprefijoRecibido = ...
    //FECmascaraRecibido =


    //Obtener el tipo de servicio FEC
    int FECservicioRecibido;
    //COMPLETAR EN MODO INGENIER�A DEL TR�FICO FECservicioRecibido = ...

    //COMPLETAR EN MODO INGENIER�A DEL TR�FICO
    //LFIBFECprefijo[siguienteFila] = ...
    //LFIBFECmascara[siguienteFila] = ...
    //LFIBFECservicio[siguienteFila] = ...
    //LFIBNextHop[siguienteFila] =...



     LFIBEntradaLSP[siguienteFila] = false;//LSR que no es inicio del LSP

    //Comprobar si este router es el �ltimo LSR en el campo camino
    int siguienteLSR;
    siguienteLSR = pk->getCamino(1);
    if (siguienteLSR == 0){//No hay m�s LSR en la lista. �ltimo LSR del camnio
    //Debe enviarse el mensaje RESV en sentido ascendente
             //Eligir la etiqueta de entrada
              nuevaEtiqueta = nuevaEtiqueta + 1; //�nica condici�n: que no est� ya asignada

              //COMPLETAR EN MODO INGENIER�A DEL TR�FICO la tabla LFIB
              //LFIBEtiquetaIn[siguienteFila] = ...
              //LFIBEtiquetaOut[siguienteFila]= ...//Salida del LSP
              //LFIBAccion[siguienteFila]=...

            //El paquete IP se enviar� a la subred propia (final de trayecto)
            //Determinar el puerto que conduce a la subred propia consultando la tabla de encaminamiento

            //COMPLETAR EN MODO INGENIER�A DEL TR�FICO
            //LFIBPuertoOut[siguienteFila]= ...

             siguienteFila++;//Paso a la siguente fila de la LFIB
             //Contestar con RESV al router que envi� el PATH (origen)
             //COMPLETAR EN MODO INGENIER�A DEL TR�FICO
        }
        else{ //No soy el �ltimo LSR del camino
            siguienteFila++;//Paso a la siguente fila de la LFIB

            //Propagar el PATH
            //Desplazar la lista de lista de routers en el camino
            int listaLSR[10];
            int siguiente = 0;
            while ((pk->getCamino(siguiente + 1))!=0){
                int elemento = pk->getCamino(siguiente+1);
                listaLSR[siguiente] = elemento;
                siguiente = siguiente +1;
            };
            listaLSR[siguiente] = 0;//Un cero indica fin de lista
            for (int i; i<=siguiente; i++)

           {

              };
            //COMPLETAR EN MODO INGENIER�A DEL TR�FICO
            //Propagar PATH usando la funci�n espec�fica

     };//Fin no soy el �ltimo


delete pk; //Eliminar el mensaje PATH despu�s de procesarlo
};


////////// ENV�O DE RESV  //////////////////////////////////
void router::enviarRESV(int destino, int FECprefijo,int FECmascara, int FECservicio){

  //Se env�a un mensaje RESV para la FEC indicada al destino
    //Creaci�n del paquete base
    paqueteIP *pk = new paqueteIP("paqueteIP");
    //Establecer la direcci�n origen del paquete
    //COMPLETAR EN MODO INGENIER�A DEL TR�FICO

    //Establecer la direcci�n destino del paquete
    //COMPLETAR EN MODO INGENIER�A DEL TR�FICO

    //COMPLETAR EN MODO INGENIER�A DEL TR�FICO con el campo tipoServicio (baja prioridad)

    //Indicar el tipo de paquete (RESV)
    //COMPLETAR EN MODO INGENIER�A DEL TR�FICO


     //A�adir los campos espec�ficos para el mensaje RESV
     //COMPLETAR EN MODO INGENIER�A DEL TR�FICO con los campo FEC prefijo, m�scara y servicio)


      //Consultar la tabla LFIB para obtener el valor de la etiqueta y a�adirla al paquete
     //COMPLETAR EN MODO INGENIER�A DEL TR�FICO buscando en la tabla LFIB la etiqueta elegida y a�adirla al mensaje

     //A�adir tama�o al mensaje, mediante encapsulado de un cuerpo
      int tamano = tamanoMinDatos + tamanoCabecera;
      tamano = tamano*8; //Paso de octetos a bits
      cPacket *cuerpo = new cPacket("datos", 0, tamano);
      //COMPLETAR EN MODO INGENIER�A DEL TR�FICO a�adiendo el cuerpo

     //Enviar el paquete al destino consultando la tabla de encaminamiento

       //Buscar el puerto de salida consultando en la tabla
      int puertoSalida;
      //COMPLETAR EN MODO INGENIER�A DEL TR�FICO puertoSalida =...

      //Enviar el paquete (env�o sin prioridad)
      //COMPLETAR EN MODO INGENIER�A DEL TR�FICO utilizando la funci�n espec�fica


};
////////////// PROCESAMIENTO DE RESV //////////////////////////

void router::procesarRESV(paqueteIP *pk){

       int indiceLFIB;//Indice para b�squeda en la tabla LFIB

      //Averigua el puerto desde el cual se recibi� el paquete
      cGate * gateIn = pk -> getArrivalGate();
      int puertoIn = gateIn -> getIndex();

       //Leer los datos de FEC recibidos
       int FECprefijoRecibido;
       int FECmascaraRecibido;
       int FECservicioRecibido;
       //COMPLETAR EN MODO INGENIER�A DEL TR�FICO
       //FECprefijoRecibido = ...
       //FECmacaraRecibido = ...
       //FECservicioRecibido = ...


      //Debe comprobarse si ya existe una entrada para esa FEC

      if (existeFEC(FECprefijoRecibido, FECmascaraRecibido, FECservicioRecibido)){
          //// YA EXISTE LA FILA PARA ESA FEC ///
          //Buscar el �ndice de la fila en la LFIB
          //COMPLETAR EN MODO INGENIER�A DEL TR�FICO indiceLFIB = ...


          //A continuaci�n se comprueba si el campo NextHop est� cumplimentado

          if (LFIBNextHop[indiceLFIB]!= 0){//camino bajo demanda (MODO INGENIER�A DEL TR�FICO)

                 nuevaEtiqueta = nuevaEtiqueta + 1;

                 //COMPLETAR EN MODO INGENIER�A DEL TR�FICO
                 //LFIBEtiquetaIn[indiceLFIB] = ...
                 //LFIBEtiquetaOut[indiceLFIB] = ...
                 //LFIBPuertoOut[indiceLFIB] =...


                //Debe propagar el RESV al router upstream (NextHop)
                //Buscar en la tabla el NextHop
                int nextHop;
                //COMPLETAR EN MODO INGENIER�A DEL TR�FICO nextHop = ...

                //Si el pr�ximo salto soy yo, no lo propago; en caso contrario, s� se propaga
                if (nextHop != miDireccion){
                      enviarRESV(nextHop,FECprefijoRecibido, FECmascaraRecibido, FECservicioRecibido);
                };

          }//Fin de campo NextHop distinto de cero
          else{

              EV <<"ERROR AL PROCESAR RESV: campo NextHop = 0\n";

          };
       } //Fin de ya existe una entrada

      else{
          //// TODAV�A NO EXISTE FEC //
          //ERROR: deber�a existir
          EV <<"ERROR AL PROCESAR RESV: no existe FEC\n";
      }//Fin de no existe FEC
 delete pk;


};//Fin de procesar MAPPING



/////////CLASIFICACI�N Y ETIQUETADAO DE PAQUETES ////////////
void router::clasificarEtiquetar(paqueteIP*pk, paqueteEtiquetado *pkE){

    //Toma el paqueteIP pk y lo clasifica, lo encapsula en un paquete etiquetado pkE,
    //despu�s le a�ade la etiqueta correspondiente a la FEC.
    //ESTA ETIQUETA SOLAMENTE SIRVE PARA CLASIFICAR EL PAQUETE A LA ENTRADA DEL LSP.

//CLASIFICACI�N DEL PAQUETE

    //Obtener la direcci�n destino
    int destino;
    //COMPLETAR destino = ...
    destino = pk->getDestAddr();

    //Obtener el tipo de servicio solicitado para del paquete
    int servicioSolicitado;
    //COMPLETAR servicioSolicitado = ...
    servicioSolicitado = pk->getTipoServicio();


//ENCAPSULADO Y ETIQUETADO DEL PAQUETE
    int indiceLFIB;//�ndice de la fila en la tabla LFIB
    //COMPLETAR Clasificar el paquete
    //indiceLFIB =...
    indiceLFIB = clasificaFEC(destino, servicioSolicitado);


    //Obtener la etiqueta de entrada para esa FEC
    int etiquetaIn;
    //COMPLETAR etiquetaIn = ...
    etiquetaIn = LFIBEtiquetaIn[indiceLFIB];


    //COMPLETAR encapsulando pk en el paqueteEtiquetado pkE
    pkE->encapsulate(pk);

    //COMPLETAR a�adiendo la etiqueta
    pkE->setEtiqueta(etiquetaIn);

    //A�adir el campo stack. True porque es el fondo de la pila de etiquetas
     pkE -> setStack(true);

};
///////////////////////////////////
//CAMBIO DE LA ETIQUETA DE ENTRADA POR LA DE SALIDA
void router::swap(paqueteEtiquetado* pkE){
    //COMPLETAR la funci�n (requiere varias l�neas de c�digo)
        int etiquetaIn = pkE->getEtiqueta(); // Sacamos la etiqueta del paquete pkE
        int indiceLFIB = buscaEtiquetaIn(etiquetaIn); // Comprobamos el indice de la tabla para esa etiqueta
        pkE->setEtiqueta(LFIBEtiquetaOut[indiceLFIB]); // Cambiamos la etiqueta del paquete por la del router
};

//CONMUTACI�N MEDIANTE LA ETIQUETA DEL PAQUETE ETIQUETADO

void router::conmutarMedianteEtiqueta(paqueteEtiquetado* pkE){

    EV <<"Router "<< miDireccion/256 << "\n";
    //Leer la etiqueta del paquete
    int etiquetaIn;
    //COMPLETAR etiquetaIn = ...

    EV <<"Etiqueta de entrada "<< etiquetaIn << "\n";

    //Buscar el �ndice de la etiqueta de entrada en la tabla LFIB
    int indiceLFIB;
    //COMPLETAR indiceLFIB = ...

    EV << "Indice en la LFIB " << indiceLFIB <<"\n";


    //Obtener el puerto de salida
    int puertoOut;
    //COMPLETAR puertoOut =...

    EV <<"Puerto de salida "<< puertoOut << "\n";


    //Obtener el servicio requerido para el env�o
    int servicio;
    //COMPLETAR servicio =...

    EV <<"Servicio "<< servicio << "\n";

    //Obtener el campo ACCION en la LFIB
    int accion;
    //COMPLETAR accion = ...

    if (accion == 0){//SWAP + env�o
        //COMPLETAR

        EV <<"Etiqueta de salida "<< pkE-> getEtiqueta() << "\n";
        enviarPaquete(pkE, puertoOut, servicio);
    };
    if (accion == 1){//POP + env�o
        EV <<"Desencapsular el paquete interno \n";
        //Desencapsular el paquete interno
         cPacket *paqueteInterno;
         //COMPLETAR paqueteInterno =...

         enviarPaquete(paqueteInterno, puertoOut, servicio);
         delete pkE;//Elimina el paquete externo
    };


};

//////////// INICIALIZACI�N ////////////////

void router::initialize()
{

 //Obtiene los valores de los par�metros desde el fichero de inicializaci�n

      miPrefijo = par("prefijo");
      miDireccion = miPrefijo* 256;
      indice = par("indice");
      tieneSubred = par("tieneSubred");


      conversionMascara[0] = 0;    //00000000 00000000
      conversionMascara[1] = 32768;//10000000 00000000
      conversionMascara[2] = 49152;//11000000 00000000
      conversionMascara[3] = 57344;//11100000 00000000
      conversionMascara[4] = 61440;//11110000 00000000
      conversionMascara[5] = 63488;//11111000 00000000
      conversionMascara[6] = 64512;//11111100 00000000
      conversionMascara[7] = 65024;//11111110 00000000
      conversionMascara[8] = 65280;//11111111 00000000


  //Obtenci�n del modo de trabajo
  modoIngenieriaTrafico = getParentModule()-> par("modoIngenieriaTrafico");

  //Tama�o m�ximo de la cola
  tamanoMaxCola = getParentModule()-> par("tamanoMaxCola");

  //Tama�o de paquetes
  tamanoMinDatos = getParentModule()-> par("tamanoMinDatos");
  tamanoCabecera = getParentModule()-> par("tamanoCabecera");

//Direcci�n especial
  std::string direccionEspecialStr;
  direccionEspecialStr = getParentModule()-> par("direccionEspecial").stdstringValue();
  std::string prefijoStr;
  prefijoStr = direccionEspecialStr.substr(0,3);
  int prefijoDE = atoi(prefijoStr.c_str());
  std::string equipoStr;
  equipoStr = direccionEspecialStr.substr(4,3);
  int equipoDE = atoi(equipoStr.c_str());
  direccionEspecial = prefijoDE*256 + equipoDE;
  //EV <<"Direcci�n especial: " << direccionEspecial <<"\n";

  //Carga de la tabla de encaminamiento e impresi�n por pantalla
  cargaTabla();

   /// Incializaci�n de variables para MPLS
   numVecinos = 0;
   nuevaEtiqueta = indice* 100;
   EV <<"Router: " << indice << ". Etiqueta inicial: " << nuevaEtiqueta <<"\n";
   siguienteFila= 0;

   //Inicializaci�n de variables y  vectores de resultados
   int numP = par("numPuertos");
      for (int i=0; i< numP; i++){
          probabilidadDesbordamiento[i].setName(obtenerNombre(i));
          contadorDesbordamientoCola[i]=0;
          contadorIntentoEnvio[i]=0;
       };



   //Inicializar algunas columnas de la tabla LFIB
        for (int i=0; i< 30; i++){
                  LFIBFECprefijo[i] = 0;
                  LFIBFECmascara[i] = 8;
                  LFIBFECservicio[i] = 0;
                  LFIBAccion[i] = 0;
                  LFIBNextHop[i] = 0;
                  LFIBEtiquetaIn[i] = 0;
                  LFIBEtiquetaOut[i] = 0;
                  LFIBEntradaLSP[i] = true;
         };



   enviarHELLO(); //El proceso se inicia con el env�o del mensaje HELLO


   if (modoIngenieriaTrafico)
   {
            cargaCaminos(); //Carga los caminos bajo demanda desde el fichero de inicializaci�n

            //Inicializaci�n de los caminos bajo demanda
            //Debe retrasarse para que se creen primero los caminos unsolicited

            for (int i=0; i<numCaminos; i++)
           {
           //El LSR que es entrada en el camino env�a el primer mensaje PATH
           if (miDireccion == caminos[i][0]){

               EV <<"Router " << miDireccion << " inicia camino " << i <<"\n";
               const char* nombre;
               switch (i){
                                 case 0: nombre = "a";
                                         break;
                                 case 1: nombre = "b";
                                         break;
                                 case 2: nombre = "c";
                                         break;
                                 case 3: nombre = "d";
                                         break;
                                 case 4: nombre = "k";
                                         break;
                                 case 5: nombre = "f";
                                         break;
                                 case 6: nombre = "g";
                                         break;
                                 case 7: nombre = "h";
                                         break;
                                 case 8: nombre = "i";
                                         break;
                                 case 9: nombre = "j";
                                         break;
                              };



                      //Crea el temporizador para generaci�n del primer PATH
                      cMessage *temporizador = new cMessage(nombre);
                      // Planifica la generaci�n del primer PATH
                                  double retardo = 10 + 4*i;
                                  scheduleAt(simTime().dbl()+ retardo, temporizador);

           };
       };//Fin de inicializaci�n de caminos bajo demanda

   };//Fin de modo Ingenier�a del Tr�fico
};//Fin de initialize

/////////////////////////////////////////////
// GESTI�N DE LOS MENSAJES RECIBIDOS  ///

void router::handleMessage(cMessage *msg)
{
//AUTOMENSAJES
 if (msg->isSelfMessage()){

             const char* nombreAM;
             nombreAM = msg->getName();

             const char* pRa = "a";
             const char* pRb = "b";
             const char* pRc = "c";
             const char* pRd = "d";
             const char* pRk = "k";
             const char* pRf = "f";
             const char* pRg = "g";
             const char* pRh = "h";
             const char* pRi = "i";
             const char* pRj = "j";

if (*nombreAM == *pRa or *nombreAM == *pRb or *nombreAM == *pRc or *nombreAM == *pRd or *nombreAM == *pRk or *nombreAM == *pRf
        or *nombreAM == *pRg or *nombreAM == *pRh or *nombreAM == *pRi or *nombreAM == *pRj)
{

//Automensaje indicando que debe crearse un nuevo camino bajo demanda
    int nuevoCamino;
    if (*nombreAM == *pRa){nuevoCamino = 0;}
    else
    {
        if (*nombreAM == *pRb){nuevoCamino = 1;}
        else{
            if (*nombreAM == *pRc){nuevoCamino = 2;}
            else{
                if (*nombreAM == *pRd){nuevoCamino = 3;}
                else{
                    if (*nombreAM == *pRk){nuevoCamino = 4;}
                };
        };

        };
    };
    if (*nombreAM == *pRf){nuevoCamino = 5;}
       else
       {
           if (*nombreAM == *pRg){nuevoCamino = 6;}
           else{
               if (*nombreAM == *pRh){nuevoCamino = 7;}
               else{
                   if (*nombreAM == *pRi){nuevoCamino = 8;}
                   else{
                       if (*nombreAM == *pRj){nuevoCamino = 9;}
                   };
           };

           };
       };

    iniciarLSPbajoDemanda(nuevoCamino);
    delete msg;
  }//Fin de automensaje para nuevo camino
///////////////////////////////////////////////////////////
 else{
      //Automensaje indicando que un canal ha quedado libre
      procesarAutomensajePuerto(msg);
      };

 }//Fin de automensajes


/// PAQUETES PROCEDENTES DE LOS PUERTOS DEL ROUTER ////
else{
    //Comprobar si el paquete est� etiquetado (paqueteEtiquetado)
    //o si se trata de paquete normal (paqueteIP)
    //Para ello se examina el nombre del mensaje)

    const char* nombreM;
    nombreM = msg->getName();

   // EV <<"Tipo de paquete recibido " << nombreM<< "\n";
    const char* normal = "paqueteIP";//Atenci�n: Solamente se compara la primera letra
    const char* etiquetado = "etiquetado";

//PAQUETE SIN ETIQUETAR
    if (*nombreM == *normal){
      // EV <<"Recibido paquete sin etiquetar \n";
     //Conversi�n del mensaje a paqueteIP
     paqueteIP *pk = check_and_cast< paqueteIP *>(msg);

     // Toma el mensaje recibido y examina su direcci�n destino
     int destino;
     destino = pk->getDestAddr(); //Obtiene la direcci�n destino

     //Si la direcci�n es la propia o una direcci�n especial, no debe encaminarlo (deber�a tratarse de un mensaje LDP que debe procesar

     if (destino == miDireccion){

         //Procesamiento de paquetes con destino al propio router

         // Examina el tipo de paquete (deber�a tratarse de un paquete MAPPING, PATH o RESV)

         int tipo;
         tipo = pk->getTipoPaquete();
         switch (tipo){
             case 2: procesarMAPPING(pk);
                     break;
             case 3: procesarPATH(pk);
                     break;
             case 4: procesarRESV(pk);
                     break;
         };


}//Fin de procesado de paquetes con direcci�n igual a la del router


////////////////////////////////////////////////////////////////////////

     else//La direcci�n destino no es la del router
     {

    ////////// Direcci�n multicast y paquete HELLO ////////////////////////////////////

       if (destino == direccionEspecial){//Paquete multicast
                  // Examina el tipo de paquete
                  int tipo;
                  tipo = pk->getTipoPaquete();
                  if (tipo == 1){ //Paquete HELLO
                      procesarHELLO(pk);

                  }
                  else //Otros paquetes multicast no se admiten
                  {
                      delete pk;
                  }

         }//Fin de procesar paquete multicast

       else //Debar�an ser paquetes sin etiquetar procecendes de la subred propia

           //Procesamiento de un paquete procedente de la subred propia, que debe clasificarse y conmutarse
           {
              //Creaci�n del paqueteEtiquetado que lo contendr�
                 paqueteEtiquetado *pkE = new paqueteEtiquetado("etiquetado");
               //Clasificaci�n y etiquetado
                clasificarEtiquetar(pk,pkE);
              //Conmutaci�n mediante etiquetas))
                conmutarMedianteEtiqueta(pkE); //Conmuta el paquete
          }//Fin de procesar paquete procedente de la subred propia
     }//  Fin de procesar destino distinto del router (miDirecc�n)
 }//Fin de procesar paquete sin etiqueta

 else  {//PAQUETE CON ETIQUETA
     //Comprobar que realmente es un paquete etiquetado
     if (*nombreM == *etiquetado){
         //Conversi�n del mensaje a paqueteEtiquetado
             paqueteEtiquetado *pkE = check_and_cast< paqueteEtiquetado *>(msg);
             //Obtenci�n de la etiqueta de entrada
             int etiquetaIn = pkE->getEtiqueta();
             //Comprueba que existe la etiqueta en la columna de etiquetas de entrada de la tabla LFIB
              if(existeEtiquetaIn(etiquetaIn)){
                  conmutarMedianteEtiqueta(pkE); //Conmuta el paquete
              }//Fin de existe la etiqueta en la tabla
              else {
                  //ERROr: No existe la etiqueta en la tabla
                  EV <<"Recibida etiqueta que no se encuentra en la LFIB\n";

              };
         }///Fin de if para comprobar que el paquete es etiquetado
      }////Fin de procesar paquete recibido que lleva etiqueta

    }//Fin de procesamiento de paquetes recibidos en puertos
}//Fin de handleMessage


//////////////////////////////////////////77777

void router::finish(){

//// OBTENCI�N DE RESULTADOS
   double pDesbordamiento;
   int numP = par("numPuertos");
    for (int i=0; i< numP; i++){
        pDesbordamiento = 0;
        if (contadorIntentoEnvio[i] > 0){
            pDesbordamiento = contadorDesbordamientoCola[i] / contadorIntentoEnvio[i] * 100.0;
        }
        probabilidadDesbordamiento[i].record(pDesbordamiento);
    }
    imprimirLFIB();

}


