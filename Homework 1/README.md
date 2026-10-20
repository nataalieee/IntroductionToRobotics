# Homework 1 - Basic Electrical Circuits
**Student:** Pogar Denisa Natalia  
**Group:** 251  
**Course:** Embedded Systems  

---

## Homework Description

This assignment covers the fundamentals of electrical circuits using the [Falstad Circuit Simulator](https://www.falstad.com/circuit/). The main objectives are to understand and apply Ohm's Law, Kirchhoff's Current Law (KCL), and Kirchhoff's Voltage Law (KVL), as well as to observe the behavior of capacitors in RC circuits (charging and discharging phases).

---

## 1. Series Circuit (5 V DC)

### Circuit Diagram
<img src="images/SC_5VDC_printscreen.png" alt="Series Circuit 5V DC" width="35%">

### Description and Implementation
In this stage, I designed and implemented a series circuit powered by a 5V DC voltage source:
- **Series Connection:** I connected a 5V voltage source, two resistors, and an LED in series.
- **Resistor Selection:** I calculated the resistor values so that the current passing through the LED falls within the range of 5 – 20 mA.
- **Source File:** The circuit configuration and text data can be found in the [`SC_5VDC.txt`](sources/SC_5VDC.txt) file.
- **Handwritten Calculations:** The step-by-step mathematical calculations and verification can be found in the [`calculations.pdf`](sources/SC_5VDC_calculations.pdf) file.

### Calculations and Verifications (KVL)
To validate the circuit, I carried out the following determinations:
1. **Circuit Current (I):** The single current flowing through all components connected in series.
2. **Voltage Drops:** Measuring the voltages across each resistor (U_R1, U_R2) and the LED (U_LED).
3. **Power Dissipation:** Calculating the power dissipated by each resistor (P = I² · R).
4. **Verification of Kirchhoff's Voltage Law (KVL):** Verifying the relationship U_Source = U_R1 + U_R2 + U_LED.

---

## Circuit 2: Parallel Circuit (9 V DC)

### Circuit Diagrams
<p float="left">
  <img src="images/PC_9VDC_intensity1.png" width="45%" />
  <img src="images/PC_9VDC_intensity2.png" width="45%" />
</p>

### Description and Implementation
In this stage, I designed a parallel circuit powered by a 9V DC voltage source containing two distinct parallel branches:
- **Parallel Connection:** Each branch contains a resistor connected in series with an LED, both connected in parallel across the 9V source.
- **Resistor Selection:** 
  - **Branch 1:** Selected R<sub>1</sub> = 700 Ω, resulting in a branch current I<sub>1</sub> ≈ 10 mA.
  - **Branch 2:** Selected R<sub>2</sub> = 466 Ω, resulting in a branch current I<sub>2</sub> ≈ 15 mA.
  - Both currents fall within the required 5 – 20 mA range while carrying different current values.
- **Source File:** The circuit configuration and text data can be found in the [`PC_9VDC.txt`](sources/PC_9VDC.txt) file.
- **Handwritten Calculations:** The step-by-step mathematical calculations and verification can be found in the [`calculations.pdf`](sources/SC_5VDC_calculations.pdf) file.

### Calculations and Verifications (KCL & KVL)
To validate the circuit, I performed the following determinations:
1. **Branch Currents (I<sub>1</sub>, I<sub>2</sub>):** Calculated using Ohm's Law for each branch: I = (U<sub>Source</sub> - U<sub>LED</sub>) / R.
2. **Total Current (I<sub>total</sub>):** The sum of the currents leaving the voltage source: I<sub>total</sub> = I<sub>1</sub> + I<sub>2</sub> ≈ 25 mA.
3. **Power Dissipation:** Calculating the power dissipated by each resistor: P<sub>1</sub> = I<sub>1</sub>² · R<sub>1</sub> ≈ 70 mW and P<sub>2</sub> = I<sub>2</sub>² · R<sub>2</sub> ≈ 105 mW.
4. **Verification of Kirchhoff's Current Law (KCL):** Verifying that I<sub>total</sub> = I<sub>1</sub> + I<sub>2</sub> at the main circuit node.
5. **Verification of Kirchhoff's Voltage Law (KVL):** Verifying that the voltage drop across each parallel branch equals the source voltage: U<sub>Source</sub> = U<sub>R1</sub> + U<sub>LED1</sub> = U<sub>R2</sub> + U<sub>LED2</sub> = 9 V.


---

## Circuit 3: RC Circuit (12 V DC)

### 3.1 Series Capacitors Configuration

#### Circuit Diagrams
<p float="left">
  <img src="images/RC_12V_printscreen_series.png" width="38%" />
  <img src="images/RC_12V_desc_prag.png" width="38%" />
</p>
<p float="left">
  <img src="images/RC_12V_series_timp_incarcare.png" width="38%" />
  <img src="images/RC_12V_timp_inc_maxim.png" width="38%" />
</p>

#### Description and Implementation
In this sub-stage, I analyzed an RC circuit with two identical capacitors connected in **series** powered by a 12V DC source:
- **Equivalent Capacitance:** Connecting two 10 µF capacitors in series results in an equivalent capacitance of C<sub>eq</sub> = (C<sub>1</sub> · C<sub>2</sub>) / (C<sub>1</sub> + C<sub>2</sub>) = 5 µF.
- **Circuit Behavior:** 
  - **Charging Phase:** When the switch is closed, the capacitors charge through the 300 Ω resistor. Each capacitor charges up to 6V, reaching a combined total voltage of 12V.
  - **Discharging Phase:** When the switch is opened, the energy stored in the capacitors discharges through the parallel branch containing the 1k Ω resistor and the LED, causing the LED to light up temporarily until fully discharged.
- **Source File:** The circuit configuration data can be found in the [`RC_12VDC_series.txt`](sources/RC_12V_series.txt) file.
- **Handwritten Calculations:** The step-by-step mathematical calculations and verification can be found in the [`calculations.pdf`](sources/SC_5VDC_calculations.pdf) file.

#### Calculations and Observations (Series)
1. **Equivalent Capacitance (C<sub>eq</sub>):** C<sub>eq</sub> = (10 µF · 10 µF) / (10 µF + 10 µF) = 5 µF.
2. **Charging Time Constant (τ<sub>inc</sub>):** τ<sub>inc</sub> = R<sub>charge</sub> · C<sub>eq</sub> = 300 Ω · 5 µF = 1.5 ms.
3. **Discharging Time Constant (τ<sub>desc</sub>):** τ<sub>desc</sub> = R<sub>discharge</sub> · C<sub>eq</sub> = 1300 Ω · 5 µF = 6.5 ms.
4. **Threshold Voltage (U<sub>p</sub> = 6V):**
   - **Charging Time to 6V (t<sub>inc</sub>):** Time required for the total voltage across the series pair to reach the 6V threshold during charge: t<sub>inc</sub> ≈ τ<sub>inc</sub> · ln(2) = 1.5 ms · 0.693 ≈ 1.04 ms.
   - **Discharging Time to 6V (t<sub>desc</sub>):** Time taken during discharge for the capacitor voltage to drop to 6V: t<sub>desc</sub> ≈ τ<sub>desc</sub> · ln(2) = 6.5 ms · 0.693 ≈ 4,51 ms.

---

### 3.2 Parallel Capacitors Configuration

#### Circuit Diagrams
<p float="left">
  <img src="images/RC_12V_parallel_ps.png" width="38%" />
  <img src="images/RC_12V_parallel_incarcare_prag.png" width="38%" />
</p>
<p float="left">
  <img src="images/RC_12V_parallel_timp_inc_maxim.png" width="38%" />
  <img src="images/RC_12V_parallel_timp_desc_prag.png" width="38%" />
</p>

#### Description and Implementation
In this sub-stage, I analyzed an RC circuit with two identical capacitors connected in **parallel** powered by a 12V DC source:
- **Equivalent Capacitance:** Connecting two 10 µF capacitors in parallel results in an equivalent capacitance of C<sub>eq</sub> = C<sub>1</sub> + C<sub>2</sub> = 20 µF.
- **Circuit Behavior:**
  - **Charging Phase:** Upon closing the switch, both capacitors charge simultaneously through the 300 Ω resistor. Since they are in parallel, each capacitor experiences the full source voltage of 12V.
  - **Discharging Phase:** When opening the switch, the larger equivalent capacitance (20 µF vs 5 µF) allows the circuit to store four times more total charge, keeping the LED illuminated significantly longer during discharge compared to the series configuration.
- **Source File:** The circuit configuration data can be found in the [`RC_12VDDC_parallel.txt`](sources/RC_12V_parallel.txt) file.
- **Handwritten Calculations:** The step-by-step mathematical calculations and verification can be found in the [`calculations.pdf`](sources/SC_5VDC_calculations.pdf) file.

#### Calculations and Observations (Parallel)
1. **Equivalent Capacitance (C<sub>eq</sub>):** C<sub>eq</sub> = 10 µF + 10 µF = 20 µF.
2. **Charging Time Constant (τ<sub>inc</sub>):** τ<sub>inc</sub> = R<sub>charge</sub> · C<sub>eq</sub> = 300 Ω · 20 µF = 6 ms.
3. **Discharging Time Constant (τ<sub>desc</sub>):** τ<sub>desc</sub> = R<sub>discharge</sub> · C<sub>eq</sub> = 1300 Ω · 20 µF = 20 ms.
4. **Threshold Voltage (U<sub>p</sub> = 6V):**
   - **Charging Time to 6V (t<sub>inc</sub>):** Time required for the parallel capacitors to reach 6V (50% of 12V): t<sub>inc</sub> ≈ τ<sub>inc</sub> · ln(2) = 6 ms · 0.693 ≈ 4.16 ms.
  - **Discharging Time to 6V (t<sub>desc</sub>):** Time taken for the voltage to drop to 6V during discharge: t<sub>desc</sub> ≈ τ<sub>desc</sub> · ln(2) = 26 ms · 0.693 ≈ 18.02 ms.

### 3.3 Conclusion & Comparison

- **Parallel vs. Series Behavior:** The parallel configuration results in a significantly larger equivalent capacitance (20 µF) compared to the series configuration (5 µF).
- **Impact on Charging & Discharging:** As a direct consequence (τ = R · C<sub>eq</sub>), the parallel circuit charges more slowly (τ<sub>inc</sub> = 6 ms vs 1.5 ms), but stores 4 times more total electrical charge (Q = C · U). Consequently, it discharges over a much longer period (τ<sub>desc</sub> = 20 ms vs 5 ms), keeping the LED illuminated for significantly more time.

---

## Project Repository Files Summary

For quick access, all source configuration files and handwritten calculations are organized below:

### Source Files  + Handwritten Calculations (`/sources`)
- 📄 [`SC_5VDC.txt`](sources/SC_5VDC.txt) — Falstad circuit data for Series Circuit (5V DC)
- 📄 [`PC_9VDC.txt`](sources/PC_9VDC.txt) — Falstad circuit data for Parallel Circuit (9V DC)
- 📄 [`RC_12VDC_series.txt`](sources/RC_12V_series.txt) — Falstad circuit data for RC Series Circuit (12V DC)
- 📄 [`RC_12VDC_parallel.txt`](sources/RC_12V_parallel.txt) — Falstad circuit data for RC Parallel Circuit (12V DC)
- 📑 [`calculations.pdf`](sources/calculations.pdf) — KVL and Ohm's Law verifications for Series Circuit
