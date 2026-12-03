#include <iostream>
#include <sstream>
#include <iomanip>
#include <string>
#include <vector>
#include <random>
#include <chrono>
#include <thread>
#include <algorithm>
#include <cstdlib>
#include <csignal>
#include <signal.h>

using namespace std;

const long PTR = 4;
volatile sig_atomic_t interrumpido = 0;

void manejarSigint(int){
	interrumpido = 1;
}

struct Archivo {
	int id;
	long tam;
	vector<int> datos;
	vector<int> indices;
	long extra = 0;
};

struct Disco {
	int nb = 0;
	long B = 0;
	string mec;
	long tam_min = 0;
	long tam_max = 0;
	vector<int> dueño;
	int libres = 0;
	vector<Archivo> archivos;
	int siguiente_id = 1;
	int creados = 0;
	int eliminados = 0;
	long accesos_total = 0;
	int accesos_cant = 0;
	mt19937 rng;
};

string formato(double valor, int decimales){
	ostringstream salida;
	salida << fixed << setprecision(decimales) << valor;
	return salida.str();
}

long azar(Disco &d, long a, long b){
	return uniform_int_distribution<long>(a, b)(d.rng);
}

int mayorHueco(Disco &d, int &huecos){
	int mejor = 0;
	int actual = 0;
	huecos = 0;

	for (int i = 0; i < d.nb; i++){
		if (d.dueño[i] == -1){
			if (actual == 0){
				huecos++;
			}
			actual++;
			mejor = max(mejor, actual);
		}
		else {
			actual = 0;
		}
	}
	return mejor;
}

double fragExterna(Disco &d){
	int huecos;
	int mayor = mayorHueco(d, huecos);
	if (d.libres == 0){
		return 0.0;
	}
	return 100.0 * (1.0 - (double)mayor / d.libres);
}

bool buscarContiguo(Disco &d, int n, int &ini){
	int actual = 0;
	for (int i = 0; i < d.nb; i++){
		if (d.dueño[i] == -1){
			actual++;
			if (actual == n){
				ini = i - n + 1;
				return true;
			}
		}
		else {
			actual = 0;
		}
	}
	return false;
}

vector<int> tomarLibres(Disco &d, int n){
	vector<int> resultado;
	for (int i = 0; i < d.nb && (int)resultado.size() < n; i++){
		if (d.dueño[i] == -1){
			resultado.push_back(i);
		}
	}
	return resultado;
}

string listaBloques(const vector<int> &v){
	string texto;
	int grupos = 0;
	size_t i = 0;

	while (i < v.size()){
		size_t j = i;
		while (j + 1 < v.size() && v[j + 1] == v[j] + 1){
			j++;
		}
		if (grupos == 10){
			texto += ",...";
			break;
		}
		if (!texto.empty()){
			texto += ",";
		}
		texto += to_string(v[i]);
		if (j > i){
			texto += "-" + to_string(v[j]);
		}
		grupos++;
		i = j + 1;
	}
	return texto;
}

void mostrarFrag(Disco &d){
	int huecos;
	int mayor = mayorHueco(d, huecos);
	cout << "    Fragmentacion externa: " << formato(fragExterna(d), 1) << "% (libres: " << d.libres << ", huecos: " << huecos << ", hueco mayor: " << mayor << ")" << endl;
}

bool crear(Disco &d, string &razon){
	Archivo a;
	a.id = d.siguiente_id;
	a.tam = azar(d, d.tam_min, d.tam_max) * 1024;
	long n_datos;

	if (d.mec == "contigua"){
		n_datos = (a.tam + d.B - 1) / d.B;
		if (n_datos > d.libres){
			razon = "espacio insuficiente";
			return false;
		}
		int ini;
		if (!buscarContiguo(d, (int)n_datos, ini)){
			razon = "fragmentacion externa (no hay un hueco contiguo suficiente)";
			return false;
		}
		for (int i = 0; i < n_datos; i++){
			a.datos.push_back(ini + i);
		}
	}
	else if (d.mec == "enlazada"){
		n_datos = (a.tam + (d.B - PTR) - 1) / (d.B - PTR);
		if (n_datos > d.libres){
			razon = "espacio insuficiente";
			return false;
		}
		a.datos = tomarLibres(d, (int)n_datos);
		a.extra = n_datos * PTR;
	}
	else {
		n_datos = (a.tam + d.B - 1) / d.B;
		long por_indice = d.B / PTR;
		long n_indices = (n_datos + por_indice - 1) / por_indice;
		if (n_datos + n_indices > d.libres){
			razon = "espacio insuficiente";
			return false;
		}
		vector<int> bloques = tomarLibres(d, (int)(n_datos + n_indices));
		a.indices.assign(bloques.begin(), bloques.begin() + n_indices);
		a.datos.assign(bloques.begin() + n_indices, bloques.end());
		a.extra = n_indices * d.B;
	}

	for (int b : a.datos){
		d.dueño[b] = a.id;
	}
	for (int b : a.indices){
		d.dueño[b] = a.id;
	}
	d.libres -= (int)(a.datos.size() + a.indices.size());
	d.siguiente_id++;
	d.creados++;

	cout << "  [CREAR] archivo_" << a.id << ": " << a.tam / 1024 << " KB, " << a.datos.size() << " bloques de datos";
	if (!a.indices.empty()){
		cout << " + " << a.indices.size() << " de indice";
	}
	cout << endl;
	if (!a.indices.empty()){
		cout << "          indice: " << listaBloques(a.indices) << endl;
	}
	cout << "          bloques: " << listaBloques(a.datos) << endl;

	d.archivos.push_back(a);
	return true;
}

void eliminar(Disco &d){
	if (d.archivos.empty()){
		return;
	}

	size_t k = (size_t)azar(d, 0, (long)d.archivos.size() - 1);
	Archivo a = d.archivos[k];

	for (int b : a.datos){
		d.dueño[b] = -1;
	}
	for (int b : a.indices){
		d.dueño[b] = -1;
	}
	d.libres += (int)(a.datos.size() + a.indices.size());
	d.archivos.erase(d.archivos.begin() + k);
	d.eliminados++;

	cout << "  [ELIMINAR] archivo_" << a.id << ": se liberan " << a.datos.size() + a.indices.size() << " bloques (" << listaBloques(a.datos) << ")" << endl;
}

void acceder(Disco &d){
	if (d.archivos.empty()){
		return;
	}

	Archivo &a = d.archivos[(size_t)azar(d, 0, (long)d.archivos.size() - 1)];
	long pos = azar(d, 0, a.tam - 1);
	long k;
	int fisico;
	int accesos;

	cout << "  [ACCESO] archivo_" << a.id << ", posicion " << pos << " (byte): ";

	if (d.mec == "contigua"){
		k = pos / d.B;
		fisico = a.datos[k];
		accesos = 1;
		cout << "bloque logico " << k << " -> bloque fisico " << fisico << ", accesos: " << accesos << " (acceso directo: inicio " << a.datos[0] << " + " << k << ")" << endl;
	}
	else if (d.mec == "enlazada"){
		k = pos / (d.B - PTR);
		fisico = a.datos[k];
		accesos = (int)k + 1;
		cout << "bloque logico " << k << " -> bloque fisico " << fisico << ", accesos: " << accesos << " (se recorre la cadena desde el primer bloque)" << endl;
	}
	else {
		k = pos / d.B;
		long por_indice = d.B / PTR;
		long j = k / por_indice;
		fisico = a.datos[k];
		accesos = (int)j + 2;
		cout << "bloque logico " << k << " -> bloque fisico " << fisico << ", accesos: " << accesos << " (" << j + 1 << " de indice + 1 de datos)" << endl;
	}

	d.accesos_total += accesos;
	d.accesos_cant++;
}

void estadisticas(Disco &d){
	int huecos;
	int mayor = mayorHueco(d, huecos);
	long extra = 0;
	long datos = 0;

	for (const auto &a : d.archivos){
		extra += a.extra;
		datos += a.tam;
	}
	int usados = d.nb - d.libres;

	cout << endl << "========== ESTADISTICAS FINALES ==========" << endl;
	cout << "Mecanismo de asignacion: " << d.mec << endl;
	cout << "Bloques del disco: " << d.nb << " (tamaño de bloque: " << d.B / 1024 << " KB)" << endl;
	cout << "Utilizacion del disco: " << usados << " de " << d.nb << " bloques (" << formato(100.0 * usados / d.nb, 2) << "%), libres: " << d.libres << endl;
	cout << "Archivos creados: " << d.creados << endl;
	cout << "Archivos eliminados: " << d.eliminados << endl;
	cout << "Archivos presentes al final: " << d.archivos.size() << endl;
	cout << "Datos almacenados: " << formato(datos / 1024.0, 1) << " KB, espacio de punteros/indices: " << formato(extra / 1024.0, 1) << " KB" << endl;
	cout << "Fragmentacion externa: " << formato(fragExterna(d), 2) << "% (huecos: " << huecos << ", hueco mayor: " << mayor << " bloques, libres: " << d.libres << ")" << endl;
	if (d.accesos_cant > 0){
		cout << "Promedio de accesos para localizar bloques: " << formato((double)d.accesos_total / d.accesos_cant, 2) << " (" << d.accesos_cant << " accesos simulados)" << endl;
	}
	else {
		cout << "Promedio de accesos para localizar bloques: sin accesos simulados" << endl;
	}
	cout << "==========================================" << endl;
}

bool leerEntero(const char *texto, long &valor){
	char *fin;
	valor = strtol(texto, &fin, 10);
	return *texto != '\0' && *fin == '\0';
}

void mostrarUso(const char *programa){
	cerr << "Uso: " << programa << " disco_MB bloque_KB mecanismo min_KB max_KB [velocidad] [semilla]" << endl;
	cerr << "  disco_MB   tamaño del disco en MB (>= 1)" << endl;
	cerr << "  bloque_KB  tamaño de cada bloque en KB (>= 1)" << endl;
	cerr << "  mecanismo  contigua | enlazada | indexada" << endl;
	cerr << "  min_KB     tamaño minimo de archivo en KB (>= 1)" << endl;
	cerr << "  max_KB     tamaño maximo de archivo en KB (>= min_KB)" << endl;
	cerr << "  velocidad  opcional, factor para acelerar el tiempo (por defecto 1 = tiempo real)" << endl;
	cerr << "  semilla    opcional, semilla aleatoria" << endl;
}

int main(int argc, char *argv[]) {
	struct sigaction sa;
	sa.sa_handler = manejarSigint;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;
	sigaction(SIGINT, &sa, nullptr);
	sigaction(SIGTERM, &sa, nullptr);

	if (argc < 6 || argc > 8){
		mostrarUso(argv[0]);
		return 1;
	}

	long disco, bloque, minimo, maximo;
	long velocidad = 1;
	long semilla = 0;
	bool hay_semilla = false;

	if (!leerEntero(argv[1], disco) || disco < 1){
		cerr << "ERROR: disco_MB debe ser un entero >= 1" << endl;
		return 1;
	}
	if (!leerEntero(argv[2], bloque) || bloque < 1){
		cerr << "ERROR: bloque_KB debe ser un entero >= 1" << endl;
		return 1;
	}

	string mecanismo = argv[3];
	if (mecanismo != "contigua" && mecanismo != "enlazada" && mecanismo != "indexada"){
		cerr << "ERROR: mecanismo debe ser contigua, enlazada o indexada" << endl;
		return 1;
	}

	if (!leerEntero(argv[4], minimo) || minimo < 1){
		cerr << "ERROR: min_KB debe ser un entero >= 1" << endl;
		return 1;
	}
	if (!leerEntero(argv[5], maximo) || maximo < minimo){
		cerr << "ERROR: max_KB debe ser un entero >= min_KB" << endl;
		return 1;
	}
	if (argc >= 7 && (!leerEntero(argv[6], velocidad) || velocidad < 1 || velocidad > 1000)){
		cerr << "ERROR: velocidad debe ser un entero entre 1 y 1000" << endl;
		return 1;
	}
	if (argc == 8){
		if (!leerEntero(argv[7], semilla)){
			cerr << "ERROR: semilla debe ser un entero" << endl;
			return 1;
		}
		hay_semilla = true;
	}

	if (bloque > disco * 1024){
		cerr << "ERROR: el bloque no puede ser mayor que el disco" << endl;
		return 1;
	}

	long nb = disco * 1024 / bloque;
	if (nb < 2){
		cerr << "ERROR: el disco debe tener al menos 2 bloques" << endl;
		return 1;
	}
	if (nb > 50000000){
		cerr << "ERROR: demasiados bloques (" << nb << ")" << endl;
		return 1;
	}
	if (mecanismo == "enlazada" && bloque * 1024 <= PTR){
		cerr << "ERROR: el bloque es demasiado pequeño para guardar un puntero" << endl;
		return 1;
	}
	if (mecanismo == "indexada" && bloque * 1024 < PTR){
		cerr << "ERROR: el bloque es demasiado pequeño para guardar un puntero" << endl;
		return 1;
	}

	Disco d;
	d.nb = (int)nb;
	d.B = bloque * 1024;
	d.mec = mecanismo;
	d.tam_min = minimo;
	d.tam_max = maximo;
	d.dueño.assign(nb, -1);
	d.libres = (int)nb;
	d.rng.seed(hay_semilla ? (unsigned)semilla : (unsigned)random_device()());

	cout << "Simulacion: disco " << disco << " MB, bloque " << bloque << " KB (" << nb << " bloques), mecanismo " << mecanismo << ", archivos entre " << minimo << " y " << maximo << " KB, velocidad x" << velocidad << endl;
	if (mecanismo == "enlazada"){
		cout << "Cada bloque reserva " << PTR << " bytes para el puntero al siguiente bloque" << endl;
	}
	if (mecanismo == "indexada"){
		cout << "Bloque indice: " << (bloque * 1024) / PTR << " punteros por bloque (si no alcanza, se encadenan bloques indice)" << endl;
	}

	long t = 0;
	string razon;
	bool fallo = false;

	while (!interrumpido){
		cout << "[t=" << t << "s]" << endl;

		if (t % 2 == 0){
			if (!crear(d, razon)){
				cout << "  [FIN] No se pudo almacenar el archivo_" << d.siguiente_id << ": " << razon << endl;
				fallo = true;
				break;
			}
		}

		if (t >= 30 && (t - 30) % 5 == 0){
			eliminar(d);
			acceder(d);
			mostrarFrag(d);
		}

		this_thread::sleep_for(chrono::milliseconds(1000 / velocidad));
		t++;
	}

	if (!fallo){
		cout << endl << "Simulacion interrumpida por el usuario" << endl;
	}
	estadisticas(d);
	return 0;
}
