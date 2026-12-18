USE Recupero_Credito_db;

-- Inserimento Portafoglio_npl
INSERT INTO Portafoglio_npl (nome_portafoglio, cedente, stato_portafoglio, importo_totale_nominale, prezzo_acquisto, data_acquisto)
VALUES 
('Alpha 2024', 'Banca Esempio SPA', 'Attivo', 1500000.00, 150000.00, '2024-01-15'),
('Beta Retail 2023', 'Finanziaria Credito', 'Attivo', 850000.00, 75000.00, '2023-09-10'),
('Gamma Corporate 2024', 'Banca Popolare', 'Attivo', 3200000.00, 290000.00, '2024-04-20');

-- Inserimento Soggetto 
INSERT INTO Soggetto (tipo_soggetto, cod_fiscale, nome, cognome, data_nascita, indirizzo, numero_telefono, email)
VALUES
('Debitore', 'RSSMRA80A01H501U', 'Mario', 'Rossi', '1980-01-01', 'Via Roma 1, Milano', '3331234567', 'mario.rossi@email.it'),
('Azienda', '01234567890', 'Azienda Beta Srl', 'Non Applicabile', '2010-05-15', 'Via Torino 10, Torino', '011987654', 'info@aziendabeta.it'),
('Garante', 'BNCGNN75B12H501P', 'Giovanna', 'Bianchi', '1975-02-12', 'Via Napoli 45, Roma', '3459876543', 'g.bianchi@email.it'),
('Debitore', 'VRDLGU90C15F205W', 'Luigi', 'Verdi', '1990-03-15', 'Via Venezia 8, Firenze', '3315556667', 'luigi.verdi@email.it'),
('Azienda', '09876543211', 'Omega Costruzioni SpA', 'Non Applicabile', '2005-11-20', 'Viale dell''Industria 55, Bologna', '051444333', 'amm@omega.it');

-- Inserimento Operatore
INSERT INTO Operatore (nome, cognome, email, stato_attivo)
VALUES
('Giulia', 'Bianchi', 'g.bianchi@recuperocrediti.it', TRUE),
('Marco', 'Verdi', 'm.verdi@recuperocrediti.it', TRUE),
('Sara', 'Esposito', 's.esposito@recuperocrediti.it', TRUE),
('Andrea', 'Romano', 'a.romano@recuperocrediti.it', FALSE); 

-- Inserimento Contratto 
INSERT INTO Contratto (portafoglio, cliente_inadempiente, numero_contratto_originario, tipo_contratto, data_sottoscrizione, data_risoluzione)
VALUES
(1, 1, 'MUT-2018-001', 'Mutuo Ipotecario', '2018-05-20', '2023-11-10'),
(1, 2, 'FIN-2020-088', 'Finanziamento Aziendale', '2020-03-15', '2023-12-05'),
(2, 3, 'C-PREST-190', 'Prestito Personale', '2021-06-10', '2023-01-15'),
(2, 4, 'C-AUTO-404', 'Prestito Finalizzato (Auto)', '2022-01-20', '2023-08-30'),
(3, 5, 'FIDO-COR-99', 'Scoperto di Conto', '2019-11-05', '2024-01-10');

-- Inserimento Pratica_npl
INSERT INTO Pratica_npl (contratto, operatore_assegnato, stato_pratica, ammontare_dovuto, debito_residuo, interessi_mora)
VALUES
(1, 1, 'Piano Rientro', 45000.00, 46500.00, 1500.00),      -- Mario Rossi (Modificato in Piano Rientro)
(2, 2, 'Piano Rientro', 12000.00, 12500.00, 500.00),       -- Azienda Beta
(3, 3, 'Irreperibile', 8500.00, 9200.00, 700.00),          -- Giovanna Bianchi
(4, 1, 'Piano Rientro', 15000.00, 15800.00, 800.00),       -- Luigi Verdi
(5, 2, 'Legale', 85000.00, 93000.00, 8000.00);             -- Omega Costruzioni

-- Inserimento Comunicazione
INSERT INTO Comunicazione (pratica, operatore, soggetto, data_contatto, tipo_contatto, esito, note_operatore)
VALUES
(1, 1, 1, '2024-03-11 16:45:00', 'Telefono', 'Accordo raggiunto', 'Chiuso piano in 3 rate.'),
(2, 2, 2, '2024-01-15 09:15:00', 'Email', 'Contatto stabilito', 'Richiesto piano a rate.'),
(3, 3, 3, '2024-02-20 11:00:00', 'Raccomandata A/R', 'Tornata al mittente', 'Sconosciuto.'),
(4, 1, 4, '2024-04-05 14:20:00', 'Telefono', 'Accordo raggiunto', 'Chiuso piano 30 rate.'),
(5, 2, 5, '2024-05-10 10:00:00', 'Pec', 'Diffida Legale', 'Inviata messa in mora.');

-- Inserimento Piano_rientro 
INSERT INTO Piano_rientro (pratica, stato_piano, numero_rate, importo_rata, frequenza, data_accordo)
VALUES
(1, 'Attivo', 3, 1500.00, 'Mensile', '2024-03-15'),        -- Piano per Mario Rossi
(2, 'Attivo', 24, 500.00, 'Mensile', '2024-02-01'),        -- Piano Azienda Beta
(4, 'Attivo', 30, 500.00, 'Mensile', '2024-04-05');        -- Piano Luigi Verdi

-- Inserimento Pagamento (ZERO NULL IN TUTTE LE COLONNE)
INSERT INTO Pagamento (pratica, piano, stato_pagamento, importo_pagato, modalita_pagamento, data_pagamento, data_ricevuta)
VALUES
-- Pagamenti Azienda Beta (Pratica 2, Piano 2)
(2, 2, 'Incassato', 500.00, 'Bonifico', '2024-02-28', '2024-03-01'),
(2, 2, 'Incassato', 500.00, 'Bonifico', '2024-03-28', '2024-04-02'),
(2, 2, 'In attesa', 500.00, 'Bonifico', '2024-04-28', '2024-05-02'), -- Data ricevuta stimata

-- Pagamenti Luigi Verdi (Pratica 4, Piano 3)
(4, 3, 'Incassato', 500.00, 'Addebito SDD', '2024-05-05', '2024-05-06'),
(4, 3, 'Stornato', 500.00, 'Addebito SDD', '2024-06-05', '2024-06-07'), -- Data notifica storno

-- Pagamento Mario Rossi (Pratica 1, Piano 1) 
(1, 1, 'Incassato', 1500.00, 'Bonifico', '2024-04-10', '2024-04-12');