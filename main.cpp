#include <windows.h>
#include <sqlext.h>
#include <sqltypes.h>
#include <sql.h>
#include <iostream>
#include <iomanip>
#include <string>
#include <vector>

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

void imprimirTabla(const std::string& titulo,
                   const std::vector<std::string>& encabezados,
                   const std::vector<std::vector<std::string>>& filas,
                   const std::vector<int>& anchos) {
    std::cout << "\n=== " << titulo << " ===\n";
    imprimirLinea(anchos);
    imprimirFila(encabezados, anchos);
    imprimirLinea(anchos);
    for (const auto& fila : filas) {
        imprimirFila(fila, anchos);
    }
    imprimirLinea(anchos);
}

std::vector<std::vector<std::string>> ejecutarConsulta(SQLHDBC hDbc, const std::wstring& query, int numColumnas) {
    std::vector<std::vector<std::string>> resultados;
    SQLHSTMT hStmt = SQL_NULL_HSTMT;

    if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt))) {
        return resultados;
    }

    if (SQL_SUCCEEDED(SQLExecDirectW(hStmt, const_cast<SQLWCHAR*>(query.c_str()), SQL_NTS))) {
        while (SQLFetch(hStmt) == SQL_SUCCESS) {
            std::vector<std::string> fila;
            for (int col = 1; col <= numColumnas; ++col) {
                char buffer[256] = {0};
                SQLLEN indicador = 0;
                SQLGetData(hStmt, col, SQL_C_CHAR, buffer, sizeof(buffer), &indicador);
                fila.push_back(indicador == SQL_NULL_DATA ? "NULL" : std::string(buffer));
            }
            resultados.push_back(fila);
        }
    } else {
        std::cerr << "[Error] No se pudo ejecutar una de las consultas SQL.\n";
    }

    SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
    return resultados;
}

int main() {
    SQLHENV hEnv = SQL_NULL_HENV;
    SQLHDBC hDbc = SQL_NULL_HDBC;

    SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &hEnv);
    SQLSetEnvAttr(hEnv, SQL_ATTR_ODBC_VERSION, (SQLPOINTER)SQL_OV_ODBC3, 0);
    SQLAllocHandle(SQL_HANDLE_DBC, hEnv, &hDbc);

    SQLWCHAR connStr[] =
        L"DRIVER={ODBC Driver 17 for SQL Server};SERVER=DESKTOP-5GON68M\\SQLEXPRESS;DATABASE=EmpresaUNI;Trusted_Connection=Yes;TrustServerCertificate=Yes;";

    SQLRETURN ret = SQLDriverConnectW(hDbc, NULL, connStr, SQL_NTS, NULL, 0, NULL, SQL_DRIVER_NOPROMPT);

    if (SQL_SUCCEEDED(ret)) {
        std::cout << "[OK] Conectado correctamente a DESKTOP-5GON68M\\SQLEXPRESS / EmpresaUNI\n";

        // 1. TABLA DE CENTROS
        auto filasCentros = ejecutarConsulta(
            hDbc,
            L"SELECT NumeroCentro, NombreCentro, Ciudad FROM Centros ORDER BY NumeroCentro;",
            3
        );
        imprimirTabla(
            "1. CATALOGO DE CENTROS",
            {"NumCentro", "NombreCentro", "Ciudad"},
            filasCentros,
            {12, 32, 20}
        );

        // 2. TABLA DE EMPLEADOS
        auto filasEmpleados = ejecutarConsulta(
            hDbc,
            L"SELECT NumeroEmpleado, Nombre, ApellidoPaterno, ApellidoMaterno, "
            L"CONVERT(VARCHAR(10), FechaNacimiento, 103), RFC, CentroTrabajo, Puesto, DescripcionPuesto, "
            L"CASE WHEN EsDirectivo = 1 THEN 'Si' ELSE 'No' END "
            L"FROM Empleados ORDER BY NumeroEmpleado;",
            10
        );
        imprimirTabla(
            "2. TABLA DE EMPLEADOS",
            {"NumEmp", "Nombre", "ApPaterno", "ApMaterno", "FechaNac", "RFC", "Centro", "Puesto", "DescPuesto", "Directivo"},
            filasEmpleados,
            {8, 12, 13, 13, 12, 15, 10, 10, 18, 11}
        );

        // 3. TABLA DE DIRECTIVOS
        auto filasDirectivos = ejecutarConsulta(
            hDbc,
            L"SELECT NumeroEmpleado, Nombre, ApellidoPaterno, ApellidoMaterno, CentroTrabajo, DescripcionPuesto "
            L"FROM Empleados WHERE EsDirectivo = 1 ORDER BY NumeroEmpleado;",
            6
        );
        imprimirTabla(
            "3. TABLA DE DIRECTIVOS",
            {"NumEmp", "Nombre", "ApPaterno", "ApMaterno", "Centro", "DescPuesto"},
            filasDirectivos,
            {8, 14, 15, 15, 12, 22}
        );

        // 4. REPORTE GENERAL (JOIN EMPLEADOS + CENTROS)
        auto filasReporte = ejecutarConsulta(
            hDbc,
            L"SELECT e.NumeroEmpleado, e.Nombre, e.ApellidoPaterno, e.ApellidoMaterno, "
            L"CONVERT(VARCHAR(10), e.FechaNacimiento, 103), e.RFC, "
            L"ISNULL(c.NombreCentro, e.CentroTrabajo), e.DescripcionPuesto, "
            L"CASE WHEN e.EsDirectivo = 1 THEN 'Si' ELSE 'No' END "
            L"FROM Empleados e "
            L"LEFT JOIN Centros c ON e.CentroTrabajo = c.NumeroCentro "
            L"ORDER BY e.NumeroEmpleado;",
            9
        );
        imprimirTabla(
            "4. REPORTE GENERAL DE EMPLEADOS (EMPRESA UNI)",
            {"NumEmp", "Nombre", "ApPaterno", "ApMaterno", "FechaNac", "RFC", "NombreCentro", "DescPuesto", "EsDirectivo"},
            filasReporte,
            {8, 12, 13, 13, 12, 15, 28, 18, 13}
        );

        SQLDisconnect(hDbc);
    } else {
        std::cerr << "[Error] No se pudo conectar a SQL Server (DESKTOP-5GON68M\\SQLEXPRESS / EmpresaUNI).\n";
    }

    SQLFreeHandle(SQL_HANDLE_DBC, hDbc);
    SQLFreeHandle(SQL_HANDLE_ENV, hEnv);

    std::cout << "\nPresiona Enter para salir...";
    std::cin.get();
    return 0;
}