#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <windows.h>
#include <sql.h>
#include <sqlext.h>

class Empleado {
protected:
    int numeroEmpleado;
    std::string nombre;
    std::string apellidoPaterno;
    std::string apellidoMaterno;
    std::string fechaNacimiento;
    std::string rfc;
    std::string centroTrabajo;
    std::string nombreCentro;
    std::string puesto;
    std::string descripcionPuesto;
    bool esDirectivo;

public:
    Empleado() : numeroEmpleado(0), esDirectivo(false) {}

    Empleado(int numEmp, std::string nom, std::string apPat, std::string apMat,
             std::string fechaNac, std::string rfcVal, std::string centro,
             std::string nomCentro, std::string pto, std::string descPto, bool directivo)
        : numeroEmpleado(numEmp), nombre(nom), apellidoPaterno(apPat),
          apellidoMaterno(apMat), fechaNacimiento(fechaNac), rfc(rfcVal),
          centroTrabajo(centro), nombreCentro(nomCentro), puesto(pto),
          descripcionPuesto(descPto), esDirectivo(directivo) {}

    virtual ~Empleado() {}

    int getNumeroEmpleado() const { return numeroEmpleado; }
    std::string getNombre() const { return nombre; }
    std::string getApellidoPaterno() const { return apellidoPaterno; }
    std::string getApellidoMaterno() const { return apellidoMaterno; }
    std::string getFechaNacimiento() const { return fechaNacimiento; }
    std::string getRFC() const { return rfc; }
    std::string getCentroTrabajo() const { return centroTrabajo; }
    std::string getNombreCentro() const { return nombreCentro; }
    std::string getPuesto() const { return puesto; }
    std::string getDescripcionPuesto() const { return descripcionPuesto; }
    bool getEsDirectivo() const { return esDirectivo; }

    virtual std::string tipoEtiqueta() const {
        return esDirectivo ? "Si" : "No";
    }
};

class Directivo : public Empleado {
private:
    std::string centroSupervisado;
    bool prestacionCombustible;

public:
    Directivo() : Empleado(), centroSupervisado(""), prestacionCombustible(false) {}

    Directivo(int numEmp, std::string nom, std::string apPat, std::string apMat,
              std::string fechaNac, std::string rfcVal, std::string centro,
              std::string nomCentro, std::string pto, std::string descPto,
              std::string centroSup, bool combustible)
        : Empleado(numEmp, nom, apPat, apMat, fechaNac, rfcVal, centro,
                   nomCentro, pto, descPto, true),
          centroSupervisado(centroSup), prestacionCombustible(combustible) {}

    std::string getCentroSupervisado() const { return centroSupervisado; }
    bool getPrestacionCombustible() const { return prestacionCombustible; }

    std::string tipoEtiqueta() const override {
        return "Si";
    }
};

bool conectarBD(SQLHENV& hEnv, SQLHDBC& hDbc, bool& conectado) {
    conectado = false;
    if (SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &hEnv) != SQL_SUCCESS) return false;
    SQLSetEnvAttr(hEnv, SQL_ATTR_ODBC_VERSION, (SQLPOINTER)SQL_OV_ODBC3, 0);
    if (SQLAllocHandle(SQL_HANDLE_DBC, hEnv, &hDbc) != SQL_SUCCESS) return false;

    SQLWCHAR connStr[] =
        L"DRIVER={ODBC Driver 17 for SQL Server};SERVER=DESKTOP-5GON68M;DATABASE=EmpresaUNI;Trusted_Connection=Yes;";

    SQLRETURN ret = SQLDriverConnectW(
        hDbc, NULL, connStr, SQL_NTS, NULL, 0, NULL, SQL_DRIVER_NOPROMPT
    );

    if (SQL_SUCCEEDED(ret)) {
        conectado = true;
        return true;
    }
    return false;
}

void desconectarBD(SQLHENV& hEnv, SQLHDBC& hDbc, bool& conectado) {
    if (hDbc != SQL_NULL_HDBC) {
        if (conectado) {
            SQLDisconnect(hDbc);
            conectado = false;
        }
        SQLFreeHandle(SQL_HANDLE_DBC, hDbc);
        hDbc = SQL_NULL_HDBC;
    }
    if (hEnv != SQL_NULL_HENV) {
        SQLFreeHandle(SQL_HANDLE_ENV, hEnv);
        hEnv = SQL_NULL_HENV;
    }
}

void imprimirLinea(const std::vector<int>& anchos) {
    for (int ancho : anchos) {
        std::cout << "+" << std::string(ancho, '-');
    }
    std::cout << "+\n";
}

void imprimirFila(const std::vector<std::string>& celdas, const std::vector<int>& anchos) {
    for (size_t i = 0; i < celdas.size() && i < anchos.size(); ++i) {
        std::string texto = celdas[i];
        if (texto.length() > static_cast<size_t>(anchos[i] - 2)) {
            texto = texto.substr(0, anchos[i] - 2);
        }
        std::cout << "| " << std::left << std::setw(anchos[i] - 2) << texto << " ";
    }
    std::cout << "|\n";
}

void imprimirEncabezadoTabla(const std::string& titulo,
                             const std::vector<std::string>& encabezados,
                             const std::vector<int>& anchos) {
    std::cout << "\n=== " << titulo << " ===\n";
    imprimirLinea(anchos);
    imprimirFila(encabezados, anchos);
    imprimirLinea(anchos);
}

void mostrarEmpleadosDesdeBD(SQLHDBC hDbc) {
    std::vector<std::string> headers = {
        "NumEmp", "Nombre", "ApPaterno", "ApMaterno",
        "FechaNac", "RFC", "NombreCentro", "DescPuesto", "EsDirectivo"
    };
    std::vector<int> anchos = {8, 12, 13, 13, 12, 15, 28, 18, 12};

    imprimirEncabezadoTabla("REPORTE DE EMPLEADOS (EMPRESA UNI)", headers, anchos);

    SQLHSTMT hStmt = SQL_NULL_HSTMT;
    if (SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt) != SQL_SUCCESS) {
        std::cout << "Error al preparar la consulta SQL.\n";
        imprimirLinea(anchos);
        return;
    }

    SQLWCHAR query[] =
        L"SELECT e.NumeroEmpleado, e.Nombre, e.ApellidoPaterno, e.ApellidoMaterno, "
        L"CONVERT(VARCHAR(10), e.FechaNacimiento, 103) AS FechaNac, e.RFC, "
        L"ISNULL(c.NombreCentro, e.CentroTrabajo) AS NombreCentro, "
        L"e.DescripcionPuesto, e.EsDirectivo "
        L"FROM Empleados e "
        L"LEFT JOIN Centros c ON e.CentroTrabajo = c.NumeroCentro "
        L"ORDER BY e.NumeroEmpleado;";

    SQLRETURN ret = SQLExecDirectW(hStmt, query, SQL_NTS);
    if (!SQL_SUCCEEDED(ret)) {
        std::cout << "No se pudo ejecutar SELECT en Empleados (verifica nombres de columnas/tablas).\n";
        imprimirLinea(anchos);
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
        return;
    }

    int numEmp = 0;
    SQLWCHAR wNombre[100]{}, wApPat[100]{}, wApMat[100]{}, wFecha[30]{};
    SQLWCHAR wRfc[30]{}, wCentro[120]{}, wDescPto[120]{};
    int flagDir = 0;
    SQLLEN indNum = 0, indNom = 0, indPat = 0, indMat = 0, indFec = 0;
    SQLLEN indRfc = 0, indCen = 0, indDesc = 0, indDir = 0;

    SQLBindCol(hStmt, 1, SQL_C_LONG, &numEmp, 0, &indNum);
    SQLBindCol(hStmt, 2, SQL_C_WCHAR, wNombre, sizeof(wNombre), &indNom);
    SQLBindCol(hStmt, 3, SQL_C_WCHAR, wApPat, sizeof(wApPat), &indPat);
    SQLBindCol(hStmt, 4, SQL_C_WCHAR, wApMat, sizeof(wApMat), &indMat);
    SQLBindCol(hStmt, 5, SQL_C_WCHAR, wFecha, sizeof(wFecha), &indFec);
    SQLBindCol(hStmt, 6, SQL_C_WCHAR, wRfc, sizeof(wRfc), &indRfc);
    SQLBindCol(hStmt, 7, SQL_C_WCHAR, wCentro, sizeof(wCentro), &indCen);
    SQLBindCol(hStmt, 8, SQL_C_WCHAR, wDescPto, sizeof(wDescPto), &indDesc);
    SQLBindCol(hStmt, 9, SQL_C_LONG, &flagDir, 0, &indDir);

    auto wToStr = [](const SQLWCHAR* wstr) -> std::string {
        if (!wstr) return "";
        int len = WideCharToMultiByte(CP_ACP, 0, wstr, -1, nullptr, 0, nullptr, nullptr);
        if (len <= 1) return "";
        std::string out(len - 1, '\0');
        WideCharToMultiByte(CP_ACP, 0, wstr, -1, &out[0], len, nullptr, nullptr);
        return out;
    };

    std::vector<Empleado> lista;
    while (SQLFetch(hStmt) == SQL_SUCCESS) {
        std::string nom = (indNom == SQL_NULL_DATA) ? "" : wToStr(wNombre);
        std::string pat = (indPat == SQL_NULL_DATA) ? "" : wToStr(wApPat);
        std::string mat = (indMat == SQL_NULL_DATA) ? "" : wToStr(wApMat);
        std::string fec = (indFec == SQL_NULL_DATA) ? "" : wToStr(wFecha);
        std::string rfc = (indRfc == SQL_NULL_DATA) ? "" : wToStr(wRfc);
        std::string cen = (indCen == SQL_NULL_DATA) ? "" : wToStr(wCentro);
        std::string des = (indDesc == SQL_NULL_DATA) ? "" : wToStr(wDescPto);
        bool dir = (indDir != SQL_NULL_DATA) && (flagDir != 0);

        if (dir) {
            lista.push_back(Directivo(numEmp, nom, pat, mat, fec, rfc, cen, cen, "", des, cen, true));
        } else {
            lista.push_back(Empleado(numEmp, nom, pat, mat, fec, rfc, cen, cen, "", des, false));
        }
    }

    for (const auto& emp : lista) {
        imprimirFila({
            std::to_string(emp.getNumeroEmpleado()),
            emp.getNombre(),
            emp.getApellidoPaterno(),
            emp.getApellidoMaterno(),
            emp.getFechaNacimiento(),
            emp.getRFC(),
            emp.getNombreCentro(),
            emp.getDescripcionPuesto(),
            emp.getEsDirectivo() ? "Si" : "No"
        }, anchos);
    }

    imprimirLinea(anchos);
    SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
}

int main() {
    SQLHENV hEnv = SQL_NULL_HENV;
    SQLHDBC hDbc = SQL_NULL_HDBC;
    bool conectado = false;

    if (conectarBD(hEnv, hDbc, conectado)) {
        std::cout << "[OK] Conectado a DESKTOP-5GON68M / EmpresaUNI.\n";
        mostrarEmpleadosDesdeBD(hDbc);
    } else {
        std::cout << "[ERROR] No se pudo conectar a SQL Server.\n";
    }

    desconectarBD(hEnv, hDbc, conectado);
    std::cout << "\nPresiona Enter para salir...";
    std::cin.get();
    return 0;
}