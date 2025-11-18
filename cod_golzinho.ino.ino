#include <Servo.h>
#include <SoftwareSerial.h>

// --- CONFIGURAÇÃO BLUETOOTH ---
SoftwareSerial btSerial(8, 9); // RX=8, TX=9

Servo servo;

// ==================================================================
// --- DICIONÁRIO DE COMANDOS ---
// ==================================================================
const char CMD_FRENTE     = 'P'; 
const char CMD_PARAR      = 'S'; 
const char CMD_RE         = 'G'; 
const char CMD_VELOCIDADE = '@'; 

const char CMD_CENTRO     = 'Q'; 
const char CMD_ESQ_TOTAL  = 'U'; 
const char CMD_ESQ_MEIA   = 'V'; 
const char CMD_DIR_TOTAL  = 'C'; 
const char CMD_DIR_MEIA   = 'B'; 

const char CMD_BUZINA_ON  = 'R'; 
const char CMD_BUZINA_OFF = 'r'; 

const char CMD_LUZ_PREFIXO= 'F'; 
const char CMD_MILHA_SUFIX= 'M'; 
const char CMD_FAROL_SUFIX= 'N'; 
const char CMD_ALTO_SUFIX = 'A'; 
const char CMD_BAIXO_SUFIX= 'B'; 

// ==================================================================
// --- DEFINIÇÃO DOS PINOS ---
// (Retornados para os pinos mais adequados após remover RGB)
// ==================================================================

#define PINO_SERVO A2          // Servo (A2 - Corrigido de D2)
#define PINO_FAROL 3           // Farol Dianteiro (PWM)
#define PINO_BUZZER 4          // Buzzer (D4)
#define PINO_PONTE_H_1 5       // Motor Fio A (PWM)
#define PINO_PONTE_H_2 6       // Motor Fio B (PWM) <--- CORRIGIDO DE 2 PARA 6

// Setas (Retornaram aos pinos que fazem mais sentido)
#define PINO_SETA_DIR_DIANT 7  // Seta Direita
#define PINO_SETA_ESQ_DIANT 12 

// Luzes Traseiras
#define PINO_LANTERNA 10       // Lanterna Traseira (D10)
#define PINO_FREIO_RE 13       // Freio e Ré (D13)

#define PINO_MILHA A3          // Farol de Milha (A3 - Corrigido de D11)
#define PINO_STATE_BT A0       

// --- VARIÁVEIS GLOBAIS ---
char Comando;        
int VelocidadePadrao = 150; 

const int BRILHO_BAIXO = 40;   
const int BRILHO_ALTO  = 255;  

// Estados
int EstadoFarolMode = 0; 
bool EstadoMilha = false;
bool EstadoFreio = false;

// Controle da Marcha Ré
bool EmMarchaRe = false;
unsigned long TempoRe = 0;
bool LuzReAcesa = false;

// Variáveis para o Pisca-Alerta
int EstadoSeta = 0; 
unsigned long TempoSeta = 0;
bool LuzSetaAcesa = false;


void setup() {
  Serial.begin(9600);       
  btSerial.begin(9600);     
  btSerial.setTimeout(10); 

  Serial.println("--- GOL QUADRADO: VERSAO FINAL ---");

  servo.attach(PINO_SERVO);
  delay(100); 
  servo.write(90); 

  // Configura Pinos
  pinMode(PINO_FAROL, OUTPUT);
  pinMode(PINO_BUZZER, OUTPUT);
  pinMode(PINO_PONTE_H_1, OUTPUT);
  pinMode(PINO_PONTE_H_2, OUTPUT);
  
  pinMode(PINO_SETA_ESQ_DIANT, OUTPUT);
  pinMode(PINO_SETA_DIR_DIANT, OUTPUT);
  
  pinMode(PINO_LANTERNA, OUTPUT);    
  pinMode(PINO_FREIO_RE, OUTPUT);    
  
  pinMode(PINO_MILHA, OUTPUT);
  pinMode(PINO_STATE_BT, INPUT);

  // Reset inicial
  analogWrite(PINO_FAROL, 0); 
  digitalWrite(PINO_LANTERNA, LOW);
  digitalWrite(PINO_FREIO_RE, LOW);
  digitalWrite(PINO_MILHA, LOW);
  
  tone(PINO_BUZZER, 1000, 100);
}

void loop() {
  
  GerenciarSetas();      
  GerenciarMarchaRe(); 
  GerenciarLanternaTraseira(); 

  if (btSerial.available()) {
    
    Comando = btSerial.read();
    
    // --- VELOCIDADE (SLIDER) ---
    if (Comando == CMD_VELOCIDADE) { 
       int NovaVelocidade = btSerial.parseInt(); 
       if (NovaVelocidade >= 0 && NovaVelocidade <= 255) {
         VelocidadePadrao = NovaVelocidade;
       }
    }

    // --- BUZINA ---
    else if (Comando == CMD_BUZINA_ON) { tone(PINO_BUZZER, 400); }
    else if (Comando == CMD_BUZINA_OFF) { noTone(PINO_BUZZER); }

    // --- DIREÇÃO ---
    else if (Comando == CMD_CENTRO) { servo.write(90); EstadoSeta = 0; ApagaSetasFisicas(); }
    else if (Comando == CMD_ESQ_TOTAL) { servo.write(10); EstadoSeta = 1; }
    else if (Comando == CMD_ESQ_MEIA) { servo.write(50); EstadoSeta = 1; }
    else if (Comando == CMD_DIR_TOTAL) { servo.write(170); EstadoSeta = 2; }
    else if (Comando == CMD_DIR_MEIA) { servo.write(130); EstadoSeta = 2; }

    // --- MOTOR (LÓGICA CORRIGIDA) ---
    else if (Comando == CMD_FRENTE) { 
      analogWrite(PINO_PONTE_H_1, 0); 
      analogWrite(PINO_PONTE_H_2, VelocidadePadrao); 
      EmMarchaRe = false;             
      digitalWrite(PINO_FREIO_RE, LOW); 
    }
    else if (Comando == CMD_PARAR) { 
      analogWrite(PINO_PONTE_H_1, 0);
      analogWrite(PINO_PONTE_H_2, 0);
      EmMarchaRe = false;              
      digitalWrite(PINO_FREIO_RE, HIGH); 
    }
    else if (Comando == CMD_RE) { 
      analogWrite(PINO_PONTE_H_1, VelocidadePadrao); 
      analogWrite(PINO_PONTE_H_2, 0);
      EmMarchaRe = true; 
    }

    // --- LUZES ---
    else if (Comando == CMD_LUZ_PREFIXO) { 
       delay(5); 
       if (btSerial.available()) {
         char Prox = btSerial.read();

         if (Prox == CMD_MILHA_SUFIX) { // FM
           EstadoMilha = !EstadoMilha; 
           digitalWrite(PINO_MILHA, EstadoMilha); 
         }
         else if (Prox == CMD_FAROL_SUFIX) { // FN
           delay(5); 
           if (btSerial.available()) {
             char Intensidade = btSerial.read();

             if (Intensidade == CMD_BAIXO_SUFIX) {
               if (EstadoFarolMode == 1) { EstadoFarolMode = 0; analogWrite(PINO_FAROL, 0); } 
               else { EstadoFarolMode = 1; analogWrite(PINO_FAROL, BRILHO_BAIXO); }
             }
             else if (Intensidade == CMD_ALTO_SUFIX) {
               if (EstadoFarolMode == 2) { EstadoFarolMode = 0; analogWrite(PINO_FAROL, 0); } 
               else { EstadoFarolMode = 2; analogWrite(PINO_FAROL, BRILHO_ALTO); }
             }
           }
         }
       }
    }
  }
}

// --- FUNÇÕES AUXILIARES ---
void GerenciarLanternaTraseira() {
  if (EstadoFarolMode > 0) {
    digitalWrite(PINO_LANTERNA, HIGH);
  } else {
    digitalWrite(PINO_LANTERNA, LOW);
  }
}

void GerenciarMarchaRe() {
  if (EmMarchaRe == false) return;
  if (millis() - TempoRe > 400) {
    TempoRe = millis();
    LuzReAcesa = !LuzReAcesa; 
    digitalWrite(PINO_FREIO_RE, LuzReAcesa);
    if (LuzReAcesa) tone(PINO_BUZZER, 800, 100); 
  }
}

void GerenciarSetas() {
  if (EstadoSeta == 0) return;
  if (millis() - TempoSeta > 400) {
    TempoSeta = millis();
    LuzSetaAcesa = !LuzSetaAcesa; 
    if (EstadoSeta == 1) { 
      digitalWrite(PINO_SETA_ESQ_DIANT, LuzSetaAcesa);
      digitalWrite(PINO_SETA_DIR_DIANT, LOW); 
    }
    else if (EstadoSeta == 2) { 
      digitalWrite(PINO_SETA_DIR_DIANT, LuzSetaAcesa);
      digitalWrite(PINO_SETA_ESQ_DIANT, LOW); 
    }
    if (LuzSetaAcesa) tone(PINO_BUZZER, 50, 30); 
  }
}

void ApagaSetasFisicas() {
  digitalWrite(PINO_SETA_ESQ_DIANT, LOW);
  digitalWrite(PINO_SETA_DIR_DIANT, LOW);
}