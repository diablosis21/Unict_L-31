-- Creazione DATABASE Recupero_Crediti_db

CREATE DATABASE IF NOT EXISTS Recupero_Credito_db;
USE Recupero_Credito_db;


-- Creazione Tabella Portafoglio_npl

CREATE TABLE IF NOT EXISTS Portafoglio_npl
(
	id_portafoglio INT AUTO_INCREMENT PRIMARY KEY,
    nome_portafoglio VARCHAR(100) NOT NULL,
    cedente VARCHAR (100),
    stato_portafoglio VARCHAR (50),
    importo_totale_nominale DECIMAL (15,2),
    prezzo_acquisto DECIMAL(15,2),
    data_acquisto DATE
);

-- Creazione Tabella Soggetto

CREATE TABLE IF NOT EXISTS Soggetto
(
	id_soggetto INT AUTO_INCREMENT PRIMARY KEY,
	tipo_soggetto VARCHAR(50),
    cod_fiscale VARCHAR(16) UNIQUE NOT NULL,
    nome VARCHAR(50),
    cognome VARCHAR(50),
    data_nascita DATE,
    indirizzo VARCHAR(150),
    numero_telefono VARCHAR(20),
    email VARCHAR(100)
);

-- Creazione Tabella Operatore

CREATE TABLE IF NOT EXISTS Operatore
(
	id_operatore INT AUTO_INCREMENT PRIMARY KEY,
    nome VARCHAR(50) NOT NULL,
    cognome VARCHAR(50) NOT NULL,
    email VARCHAR(100) UNIQUE,
    stato_attivo BOOLEAN DEFAULT TRUE
);

-- Creazione Tabella Contratto

CREATE TABLE IF NOT EXISTS Contratto
(
	id_contratto INT AUTO_INCREMENT PRIMARY KEY,
    portafoglio INT,
    cliente_inadempiente INT,
    numero_contratto_originario VARCHAR(50) NOT NULL,
	tipo_contratto VARCHAR(50),
    data_sottoscrizione DATE,
    data_risoluzione DATE,
	FOREIGN KEY (portafoglio) REFERENCES Portafoglio_npl(id_portafoglio),
    FOREIGN KEY (cliente_inadempiente) REFERENCES Soggetto(id_soggetto)
);

-- Creazione Tabella Pratica_npl

CREATE TABLE IF NOT EXISTS Pratica_npl
(
	numero_pratica INT AUTO_INCREMENT PRIMARY KEY,
	contratto INT,
    operatore_assegnato INT,
	stato_pratica VARCHAR(50),
    ammontare_dovuto DECIMAL(15,2),
    debito_residuo DECIMAL(15,2),
	interessi_mora DECIMAL(15,2),
    FOREIGN KEY (contratto) REFERENCES Contratto(id_contratto),
    FOREIGN KEY (operatore_assegnato) REFERENCES Operatore(id_operatore)
);

-- Creazione Tabella Comunicazione

CREATE TABLE IF NOT EXISTS Comunicazione 
(
	id_comunicazione INT AUTO_INCREMENT PRIMARY KEY,
    pratica INT,
	operatore INT,
    soggetto INT,
    data_contatto DATETIME,
    tipo_contatto VARCHAR(50),
    esito VARCHAR(50),
    note_operatore TEXT,
    FOREIGN KEY (operatore) REFERENCES Operatore(id_operatore),
    FOREIGN KEY (soggetto) REFERENCES Soggetto(id_soggetto),
    FOREIGN KEY (pratica) REFERENCES Pratica_npl(numero_pratica)
);

-- Creazione Tabella Piano_rientro

CREATE TABLE IF NOT EXISTS Piano_rientro
(
	numero_piano INT AUTO_INCREMENT PRIMARY KEY,
    pratica INT,
     stato_piano VARCHAR(50),
    numero_rate INT,
    importo_rata DECIMAL(15,2),
	frequenza VARCHAR(50),
    data_accordo DATE,
    FOREIGN KEY (pratica) REFERENCES Pratica_npl(numero_pratica)
);

-- Creazione Tabella Pagamento

CREATE TABLE IF NOT EXISTS Pagamento
(
	id_pagamento INT AUTO_INCREMENT PRIMARY KEY,
    pratica INT,
    piano INT,
    stato_pagamento VARCHAR(50),
    importo_pagato DECIMAL(10,2),
    modalita_pagamento VARCHAR(50),
    data_pagamento DATE,
    data_ricevuta DATE,
    FOREIGN KEY (pratica) REFERENCES Pratica_npl(numero_pratica),
    FOREIGN KEY (piano) REFERENCES Piano_rientro(numero_piano)
);



