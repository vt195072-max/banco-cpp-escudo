#include <iostream>
#include <string>
#include <vector>
#include <iomanip>

using namespace std;

// ===================== POO: CUENTAS =====================
class Cuenta {
protected:
    string numero;
    string tipo;
    double saldo;
    bool activa;

public:
    Cuenta(string num, string t, double s) : numero(num), tipo(t), saldo(s), activa(true) {}
    virtual ~Cuenta() {}

    string getNumero() const { return numero; }
    string getTipo() const { return tipo; }
    double getSaldo() const { return saldo; }
    bool estaActiva() const { return activa; }

    void cambiarEstado() { activa = !activa; }

    bool depositar(double monto) {
        if (!activa || monto <= 0) return false;
        saldo += monto;
        return true;
    }

    virtual bool retirar(double monto) {
        if (!activa || monto <= 0 || monto > saldo) return false;
        saldo -= monto;
        return true;
    }

    virtual void aplicarBeneficioMensual() {}

    void ajustarSaldo(double delta) {
        saldo += delta;
        if (saldo < 0) saldo = 0;
    }

    void mostrarInfo() const {
        cout << "  [" << tipo << "] #" << numero
             << " | Saldo: $" << fixed << setprecision(0) << saldo
             << " | Estado: " << (activa ? "ACTIVA" : "BLOQUEADA") << "\n";
    }
};

class CuentaAhorros : public Cuenta {
public:
    CuentaAhorros(string num, double s) : Cuenta(num, "AHORROS", s) {}

    void aplicarBeneficioMensual() override {
        if (!activa) return;
        double interes = saldo * 0.01;
        saldo += interes;
        cout << "  [INTERES] Abonados $" << fixed << setprecision(0) << interes << " en #" << numero << "\n";
    }
};

class CuentaCorriente : public Cuenta {
private:
    double cupoSobregiro;

public:
    CuentaCorriente(string num, double s, double cupo = 200000)
        : Cuenta(num, "CORRIENTE", s), cupoSobregiro(cupo) {}

    bool retirar(double monto) override {
        if (!activa || monto <= 0) return false;
        if (monto <= saldo + cupoSobregiro) {
            saldo -= monto;
            return true;
        }
        return false;
    }

    void aplicarBeneficioMensual() override {
        if (saldo < 0) {
            double cobro = (-saldo) * 0.02;
            saldo -= cobro;
            cout << "  [SOBREGIRO] Cargo por uso de cupo: $" << fixed << setprecision(0) << cobro << "\n";
        }
    }
};

// ===================== ESTRUCTURAS EN MEMORIA =====================
struct Movimiento {
    int id;
    string usuario;
    string cuentaOrigen;
    string cuentaDestino;
    string tipo; // DEPOSITO, RETIRO, TRANSFERENCIA, INTERES
    double monto;
    bool reversible;
};

struct Usuario {
    string user;
    string pass;
    string nombre;
    string rol; // ADMIN, TRABAJADOR, CLIENTE
    bool activo = true;
    int intentosFallidos = 0;
    vector<Cuenta*> cuentas;
};

// ===================== UTILIDADES E INNOVACION =====================
void limpiarEntrada() {
    cin.clear();
    cin.ignore(1000, '\n');
}

void imprimirComprobante(const Movimiento& m, double saldoResultante) {
    cout << "\n  +----------------------------------------+\n";
    cout << "  | COMPROBANTE #TX-" << setw(4) << setfill('0') << m.id << setfill(' ') << "                  |\n";
    cout << "  | Tipo: " << left << setw(32) << m.tipo << "|\n";
    cout << "  | Origen: " << left << setw(30) << m.cuentaOrigen << "|\n";
    cout << "  | Destino: " << left << setw(29) << m.cuentaDestino << "|\n";
    cout << "  | Monto: $" << left << setw(30) << fixed << setprecision(0) << m.monto << "|\n";
    cout << "  | Saldo resultante: $" << left << setw(19) << saldoResultante << "|\n";
    cout << "  +----------------------------------------+\n";
}

void mostrarBarraImpacto(double saldoActual, double monto) {
    double restante = saldoActual - monto;
    if (restante < 0) restante = 0;
    int llenos = (saldoActual > 0) ? (int)((restante / saldoActual) * 10) : 0;
    if (llenos > 10) llenos = 10;
    cout << "  Impacto visual: [";
    for (int i = 0; i < 10; i++) cout << (i < llenos ? "|" : ".");
    cout << "] Restante: $" << fixed << setprecision(0) << restante << "\n";
}

bool evaluarSemaforo(double saldoActual, double monto, bool permiteSobregiro = false) {
    if (monto <= 0 || (!permiteSobregiro && monto > saldoActual)) {
        cout << "  [X] Monto invalido o saldo insuficiente.\n";
        return false;
    }
    double pct = (saldoActual > 0) ? (monto / saldoActual) * 100.0 : 100.0;
    cout << "\n--- SEMAFORO FINANCIERO ---\n";
    mostrarBarraImpacto(saldoActual, monto);

    if (monto > saldoActual) {
        cout << "  [ROJO] USARAS SOBREGIRO de $" << fixed << setprecision(0) << (monto - saldoActual) << ".\n";
    } else if (pct < 30) {
        cout << "  [VERDE] Seguro (" << fixed << setprecision(1) << pct << "% del saldo).\n";
    } else if (pct <= 70) {
        cout << "  [AMARILLO] Precaucion (" << fixed << setprecision(1) << pct << "% del saldo).\n";
    } else {
        cout << "  [ROJO] ALERTA ANTI-IMPULSO (" << fixed << setprecision(1) << pct << "% del saldo).\n";
    }

    char conf;
    cout << "  Confirmar operacion? (s/n): ";
    cin >> conf;
    return (conf == 's' || conf == 'S');
}

Usuario* buscarUsuario(vector<Usuario>& usuarios, const string& user) {
    for (auto& u : usuarios) {
        if (u.user == user) return &u;
    }
    return nullptr;
}

Cuenta* buscarCuentaGlobal(vector<Usuario>& usuarios, const string& numCuenta) {
    for (auto& u : usuarios) {
        for (Cuenta* c : u.cuentas) {
            if (c->getNumero() == numCuenta) return c;
        }
    }
    return nullptr;
}

void cargarDatosQuemados(vector<Usuario>& usuarios, vector<Movimiento>& historial, int& nextTxId) {
    usuarios.push_back({"admin", "admin123", "Administrador General", "ADMIN"});
    usuarios.push_back({"trab1", "1234", "Carlos Perez", "TRABAJADOR"});

    Usuario c1 = {"valen", "1111", "Valentina Torres", "CLIENTE"};
    c1.cuentas.push_back(new CuentaAhorros("AH-1001", 1200000));
    c1.cuentas.push_back(new CuentaCorriente("CO-2001", 500000));
    usuarios.push_back(c1);

    Usuario c2 = {"santi", "2222", "Santiago Vallecilla", "CLIENTE"};
    c2.cuentas.push_back(new CuentaAhorros("AH-1002", 800000));
    usuarios.push_back(c2);

    historial.push_back({nextTxId++, "valen", "SISTEMA", "AH-1001", "DEPOSITO", 1200000, false});
}

// ===================== MENUS POR ROL =====================
void menuAdmin(vector<Usuario>& usuarios) {
    int op = 0;
    while (op != 5) {
        cout << "\n=== MENU ADMINISTRADOR ===\n";
        cout << "1. Listar trabajadores\n";
        cout << "2. Crear trabajador\n";
        cout << "3. Activar / Desactivar trabajador\n";
        cout << "4. Desbloquear usuario por escudo anti-fallos\n";
        cout << "5. Cerrar sesion\n";
        cout << "Opcion: ";
        if (!(cin >> op)) { limpiarEntrada(); continue; }

        if (op == 1) {
            for (const auto& u : usuarios) {
                if (u.rol == "TRABAJADOR")
                    cout << "  - " << u.nombre << " (" << u.user << ") | " << (u.activo ? "ACTIVO" : "INACTIVO") << "\n";
            }
        } else if (op == 2) {
            string u, p, n;
            cout << "Usuario: "; cin >> u;
            cout << "Clave: "; cin >> p;
            cout << "Nombre: "; cin.ignore(); getline(cin, n);
            usuarios.push_back({u, p, n, "TRABAJADOR"});
            cout << "  [OK] Trabajador creado.\n";
        } else if (op == 3) {
            string u;
            cout << "Usuario trabajador: "; cin >> u;
            Usuario* t = buscarUsuario(usuarios, u);
            if (t && t->rol == "TRABAJADOR") {
                t->activo = !t->activo;
                cout << "  [OK] Nuevo estado: " << (t->activo ? "ACTIVO" : "INACTIVO") << "\n";
            } else {
                cout << "  [X] Trabajador no encontrado.\n";
            }
        } else if (op == 4) {
            string u;
            cout << "Usuario a desbloquear: "; cin >> u;
            Usuario* target = buscarUsuario(usuarios, u);
            if (target) {
                target->activo = true;
                target->intentosFallidos = 0;
                cout << "  [OK] Usuario " << u << " desbloqueado.\n";
            } else {
                cout << "  [X] Usuario no encontrado.\n";
            }
        }
    }
}

void menuTrabajador(vector<Usuario>& usuarios, vector<Movimiento>& historial, int& nextTxId) {
    int op = 0;
    while (op != 5) {
        cout << "\n=== MENU TRABAJADOR ===\n";
        cout << "1. Listar clientes y cuentas\n";
        cout << "2. Crear cliente (con Ahorros y Corriente)\n";
        cout << "3. Bloquear / Desbloquear cuenta por numero\n";
        cout << "4. Ejecutar cierre mensual simulado (intereses / sobregiro)\n";
        cout << "5. Cerrar sesion\n";
        cout << "Opcion: ";
        if (!(cin >> op)) { limpiarEntrada(); continue; }

        if (op == 1) {
            for (const auto& u : usuarios) {
                if (u.rol == "CLIENTE") {
                    cout << "\nCliente: " << u.nombre << " (" << u.user << ")\n";
                    for (const Cuenta* c : u.cuentas) c->mostrarInfo();
                }
            }
        } else if (op == 2) {
            string u, p, n;
            double saldoIni;
            cout << "Usuario: "; cin >> u;
            cout << "Clave: "; cin >> p;
            cout << "Nombre: "; cin.ignore(); getline(cin, n);
            cout << "Saldo inicial: "; cin >> saldoIni;
            Usuario nuevo = {u, p, n, "CLIENTE"};
            nuevo.cuentas.push_back(new CuentaAhorros("AH-" + to_string(1003 + usuarios.size()), saldoIni));
            nuevo.cuentas.push_back(new CuentaCorriente("CO-" + to_string(2003 + usuarios.size()), 0));
            usuarios.push_back(nuevo);
            cout << "  [OK] Cliente creado con cuenta de ahorros y corriente.\n";
        } else if (op == 3) {
            string num;
            cout << "Numero de cuenta (ej: AH-1001): "; cin >> num;
            Cuenta* c = buscarCuentaGlobal(usuarios, num);
            if (c) {
                c->cambiarEstado();
                cout << "  [OK] Cuenta " << num << " ahora esta " << (c->estaActiva() ? "ACTIVA" : "BLOQUEADA") << "\n";
            } else {
                cout << "  [X] Cuenta no encontrada.\n";
            }
        } else if (op == 4) {
            for (auto& u : usuarios) {
                if (u.rol == "CLIENTE") {
                    for (Cuenta* c : u.cuentas) {
                        double antes = c->getSaldo();
                        c->aplicarBeneficioMensual();
                        double diff = c->getSaldo() - antes;
                        if (diff != 0) {
                            historial.push_back({nextTxId++, u.user, c->getNumero(), "BANCO", "INTERES", diff, false});
                        }
                    }
                }
            }
            cout << "  [OK] Cierre mensual aplicado en memoria.\n";
        }
    }
}

Cuenta* elegirCuentaCliente(Usuario& cliente) {
    if (cliente.cuentas.empty()) return nullptr;
    cout << "Selecciona cuenta:\n";
    for (size_t i = 0; i < cliente.cuentas.size(); i++) {
        cout << "  " << (i + 1) << ". ";
        cliente.cuentas[i]->mostrarInfo();
    }
    size_t idx = 0;
    cout << "Numero: ";
    if (!(cin >> idx) || idx == 0 || idx > cliente.cuentas.size()) {
        limpiarEntrada();
        return cliente.cuentas[0];
    }
    return cliente.cuentas[idx - 1];
}

void mostrarPanelSaldoCliente(const Usuario& cliente) {
    double total = 0;
    for (const Cuenta* c : cliente.cuentas) {
        total += c->getSaldo();
    }

    cout << "\n+------------------------------------------+\n";
    cout << "|  HOLA, " << left << setw(33) << cliente.nombre << "|\n";
    cout << "|  SALDO TOTAL: $" << left << setw(25) << fixed << setprecision(0) << total << "|\n";
    cout << "+------------------------------------------+\n";
    for (const Cuenta* c : cliente.cuentas) {
        cout << "  " << c->getTipo() << " (" << c->getNumero() << "): $"
             << fixed << setprecision(0) << c->getSaldo() << "\n";
    }
    cout << "--------------------------------------------\n";
}

void menuCliente(Usuario& cliente, vector<Usuario>& usuarios, vector<Movimiento>& historial, int& nextTxId) {
    int op = 0;
    while (op != 8) {
        mostrarPanelSaldoCliente(cliente);
        cout << "1. Consultar cuentas y saldos\n";
        cout << "2. Consignar / Depositar\n";
        cout << "3. Retirar (con Semaforo + Sobregiro en Corriente)\n";
        cout << "4. Transferir entre cuentas propias\n";
        cout << "5. Transferir a otra cuenta (con Semaforo)\n";
        cout << "6. Bloquear / Desbloquear cuenta\n";
        cout << "7. Historial, Comprobante y Modo Espejo\n";
        cout << "8. Cerrar sesion\n";
        cout << "Opcion: ";
        if (!(cin >> op)) { limpiarEntrada(); continue; }

        if (op == 1) {
            for (const Cuenta* c : cliente.cuentas) c->mostrarInfo();
        } else if (op == 2) {
            Cuenta* c = elegirCuentaCliente(cliente);
            if (!c) continue;
            double monto;
            cout << "Monto a consignar: "; cin >> monto;
            if (c->depositar(monto)) {
                Movimiento m{nextTxId++, cliente.user, c->getNumero(), "PROPIA", "DEPOSITO", monto, true};
                historial.push_back(m);
                imprimirComprobante(m, c->getSaldo());
            } else {
                cout << "  [X] No se pudo consignar.\n";
            }
        } else if (op == 3) {
            Cuenta* c = elegirCuentaCliente(cliente);
            if (!c) continue;
            double monto;
            cout << "Monto a retirar: "; cin >> monto;
            bool esCorriente = (c->getTipo() == "CORRIENTE");
            if (evaluarSemaforo(c->getSaldo(), monto, esCorriente) && c->retirar(monto)) {
                Movimiento m{nextTxId++, cliente.user, c->getNumero(), "CAJERO", "RETIRO", monto, true};
                historial.push_back(m);
                imprimirComprobante(m, c->getSaldo());
            }
        } else if (op == 4) {
            if (cliente.cuentas.size() < 2) {
                cout << "  [i] Necesitas al menos 2 cuentas propias.\n";
                continue;
            }
            cout << "Cuenta ORIGEN:\n";
            Cuenta* origen = elegirCuentaCliente(cliente);
            cout << "Cuenta DESTINO:\n";
            Cuenta* destino = elegirCuentaCliente(cliente);
            if (!origen || !destino || origen == destino) {
                cout << "  [X] Seleccion invalida.\n";
                continue;
            }
            double monto;
            cout << "Monto a transferir: "; cin >> monto;
            bool esCorriente = (origen->getTipo() == "CORRIENTE");
            if (evaluarSemaforo(origen->getSaldo(), monto, esCorriente) && origen->retirar(monto) && destino->depositar(monto)) {
                Movimiento m{nextTxId++, cliente.user, origen->getNumero(), destino->getNumero(), "TRANSFERENCIA", monto, true};
                historial.push_back(m);
                imprimirComprobante(m, origen->getSaldo());
            }
        } else if (op == 5) {
            Cuenta* origen = elegirCuentaCliente(cliente);
            if (!origen) continue;
            string destNum;
            double monto;
            cout << "Cuenta destino (ej: AH-1002): "; cin >> destNum;
            Cuenta* destino = buscarCuentaGlobal(usuarios, destNum);
            if (!destino || destino == origen) {
                cout << "  [X] Cuenta destino invalida.\n";
                continue;
            }
            cout << "Monto a transferir: "; cin >> monto;
            bool esCorriente = (origen->getTipo() == "CORRIENTE");
            if (evaluarSemaforo(origen->getSaldo(), monto, esCorriente) && origen->retirar(monto) && destino->depositar(monto)) {
                Movimiento m{nextTxId++, cliente.user, origen->getNumero(), destino->getNumero(), "TRANSFERENCIA", monto, true};
                historial.push_back(m);
                imprimirComprobante(m, origen->getSaldo());
            }
        } else if (op == 6) {
            Cuenta* c = elegirCuentaCliente(cliente);
            if (c) {
                c->cambiarEstado();
                cout << "  [OK] Estado: " << (c->estaActiva() ? "ACTIVA" : "BLOQUEADA") << "\n";
            }
        } else if (op == 7) {
            cout << "\n--- HISTORIAL ---\n";
            int idxUltimo = -1;
            for (int i = 0; i < (int)historial.size(); i++) {
                if (historial[i].usuario == cliente.user) {
                    cout << "  #TX-" << setw(4) << setfill('0') << historial[i].id << setfill(' ')
                         << " [" << historial[i].tipo << "] " << historial[i].cuentaOrigen
                         << " -> " << historial[i].cuentaDestino << " | $" << fixed << setprecision(0) << historial[i].monto << "\n";
                    if (historial[i].reversible) idxUltimo = i;
                }
            }
            if (idxUltimo != -1) {
                char resp;
                cout << "Deshacer ultimo movimiento reversible (Modo Espejo)? (s/n): ";
                cin >> resp;
                if (resp == 's' || resp == 'S') {
                    Movimiento& m = historial[idxUltimo];
                    Cuenta* cOrig = buscarCuentaGlobal(usuarios, m.cuentaOrigen);
                    Cuenta* cDest = buscarCuentaGlobal(usuarios, m.cuentaDestino);
                    if (m.tipo == "DEPOSITO" && cOrig) cOrig->ajustarSaldo(-m.monto);
                    else if (m.tipo == "RETIRO" && cOrig) cOrig->ajustarSaldo(m.monto);
                    else if (m.tipo == "TRANSFERENCIA" && cOrig && cDest) {
                        cOrig->ajustarSaldo(m.monto);
                        cDest->ajustarSaldo(-m.monto);
                    }
                    m.reversible = false;
                    cout << "  [OK] Movimiento revertido en memoria.\n";
                }
            }
        }
    }
}

// ===================== MODO DEMO PARA VIDEO =====================
void ejecutarModoDemo(vector<Usuario>& usuarios, vector<Movimiento>& historial, int& nextTxId) {
    cout << "\n=== DEMO RAPIDA (1 CLIC) ===\n";
    Usuario* valen = buscarUsuario(usuarios, "valen");
    Cuenta* dest = buscarCuentaGlobal(usuarios, "AH-1002");
    if (!valen || !dest || valen->cuentas.size() < 2) return;

    Cuenta* orig = valen->cuentas[0];
    orig->mostrarInfo();
    dest->mostrarInfo();

    double monto = 300000;
    mostrarBarraImpacto(orig->getSaldo(), monto);
    if (orig->retirar(monto) && dest->depositar(monto)) {
        Movimiento m{nextTxId++, "valen", orig->getNumero(), dest->getNumero(), "TRANSFERENCIA", monto, false};
        historial.push_back(m);
        imprimirComprobante(m, orig->getSaldo());
    }
    valen->cuentas[1]->aplicarBeneficioMensual();
    orig->mostrarInfo();
    dest->mostrarInfo();
}

// ===================== MAIN =====================
int main() {
    vector<Usuario> usuarios;
    vector<Movimiento> historial;
    int nextTxId = 1;
    cargarDatosQuemados(usuarios, historial, nextTxId);

    int op = 0;
    while (op != 3) {
        cout << "\n========================================\n";
        cout << "  BANCO ESCUDO - CONSOLA C++ (MEMORIA)  \n";
        cout << "========================================\n";
        cout << "1. Iniciar sesion\n";
        cout << "2. Modo Demo (para video)\n";
        cout << "3. Salir\n";
        cout << "Opcion: ";
        if (!(cin >> op)) { limpiarEntrada(); continue; }

        if (op == 1) {
            string u, p;
            cout << "Usuario: "; cin >> u;
            cout << "Clave: "; cin >> p;
            Usuario* user = buscarUsuario(usuarios, u);

            if (!user) { cout << "  [X] Usuario no existe.\n"; continue; }
            if (!user->activo) { cout << "  [BLOQUEADO] 3 intentos fallidos (pide al Admin desbloquear).\n"; continue; }
            if (user->pass != p) {
                user->intentosFallidos++;
                cout << "  [X] Clave incorrecta (" << user->intentosFallidos << "/3).\n";
                if (user->intentosFallidos >= 3) user->activo = false;
                continue;
            }

            user->intentosFallidos = 0;
            if (user->rol == "ADMIN") menuAdmin(usuarios);
            else if (user->rol == "TRABAJADOR") menuTrabajador(usuarios, historial, nextTxId);
            else menuCliente(*user, usuarios, historial, nextTxId);
        } else if (op == 2) {
            ejecutarModoDemo(usuarios, historial, nextTxId);
        }
    }

    for (auto& u : usuarios) {
        for (Cuenta* c : u.cuentas) delete c;
    }
    return 0;
}