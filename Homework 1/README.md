# Homework 1 - Basic Electrical Circuits
**Student:** Pogar Denisa Natalia  
**Grupa:** 251  
**Curs:** Introducere în Robotică  

---

## Descrierea Temei

Această temă acoperă noțiunile de bază ale circuitelor electrice, utilizând simulatorul [Falstad Circuit Simulator](https://www.falstad.com/circuit/). Obiectivele principale constau în înțelegerea și aplicarea Legii lui Ohm, a Legii I a lui Kirchhoff (KCL) și a Legii a II-a a lui Kirchhoff (KVL), precum și în observarea comportamentului condensatoarelor în circuitele RC (faza de încărcare și descărcare).

---

## 1. Series Circuit (5 V DC)

### Schema Circuitului
<img src="images/SC_5VDC_printscreen.png" alt="Series Circuit 5V DC" width="35%">

### Descriere și Implementare
În această etapă, am proiectat și realizat un circuit în serie alimentat de la o sursă de tensiune continuă de 5V:
* **Conectare în serie:** Am inserat în serie o sursă de tensiune de 5V, două rezistoare și un LED.
* **Alegerea rezistențelor:** Am calculat valorile rezistoarelor astfel încât curentul care străbate LED-ul să se afle în intervalul de 5 – 20 mA.
* **Fișier sursă:** Configurația și datele text ale circuitului se regăsesc în fișierul [`SC_5VDC.txt`](sources/SC_5VDC.txt).

### Calcule și Verificări (KVL)
Pentru validarea circuitului, am efectuat următoarele determinări:
1. **Curentul din circuit (I):** Curentul unic ce străbate toate componentele montate în serie.
2. **Căderile de tensiune:** Măsurarea tensiunilor pe fiecare rezistor (U_R1, _R2) și pe LED (U_LED).
3. **Puterea disipată:** Calculul puterii disipate pe fiecare rezistență (P = I² · R).
4. **Verificarea Legii a II-a a lui Kirchhoff (KVL):** Verificarea relației U_Sursa = U_R1 + U_R2 + U_LED.

<img src="images/SC_5VDC_photo.jpeg" alt="Calcule și Verificare KVL" width="40%">

---

## Circuit 2: Parallel Circuit (9 V DC)


---

## Circuit 3: RC Circuit (12 V DC)



