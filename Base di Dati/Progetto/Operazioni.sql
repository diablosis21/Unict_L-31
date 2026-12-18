USE Recupero_Credito_db;

-- Visualizzazione di tutti i record e campi di ogni tabella

SELECT * FROM Portafoglio_npl;
SELECT * FROM Soggetto;
SELECT * FROM Operatore;
SELECT * FROM Contratto;
SELECT * FROM Pratica_npl;
SELECT * FROM Comunicazione;
SELECT * FROM Piano_rientro;
SELECT * FROM Pagamento;

-- TEST TRIGGER controllo_contratto_data_u
UPDATE Contratto 
SET data_risoluzione = '2015-01-01' 
WHERE id_contratto = 1;

-- TEST TRIGGER protezione_pagamento_incassato
DELETE FROM Pagamento 
WHERE id_pagamento = 1;

-- TEST TRIGGER controllo_piano_rientro
INSERT INTO Piano_rientro (pratica, stato_piano, numero_rate, importo_rata, frequenza, data_accordo)
VALUES (3, 'Attivo', 10, 2000.00, 'Mensile', '2024-06-01');

-- TEST TRIGGER scala_debito_dopo_pagamento_u
UPDATE Pagamento 
SET stato_pagamento = 'Incassato' 
WHERE id_pagamento = 3;


-- Operazioni

-- O1 : Inserimento nuovo portafoglio NPL 
INSERT INTO Portafoglio_npl (nome_portafoglio, cedente, stato_portafoglio, importo_totale_nominale, prezzo_acquisto, data_acquisto)
VALUES ('Delta Corporate 2024', 'Banca Intesa SPA', 'Attivo', 2000000.00, 180000.00, '2024-06-01');


-- O2: Report mensile incassi
SELECT 
    YEAR(data_pagamento) AS anno,
    MONTH(data_pagamento) AS mese,
    COUNT(id_pagamento) AS numero_pagamenti,
    SUM(importo_pagato) AS totale_incassato
FROM Pagamento
WHERE stato_pagamento = 'Incassato'
GROUP BY YEAR(data_pagamento), MONTH(data_pagamento)
ORDER BY anno DESC, mese DESC;

-- O3: Aggiornamento dati debitore
UPDATE Soggetto
SET indirizzo = 'Corso Vittorio Emanuele 50, Milano',
    numero_telefono = '3339998877',
    email = 'mario.rossi.nuova@email.it'
WHERE id_soggetto = 1;

-- O4: Assegnazione pratica a operatore
UPDATE Pratica_npl
SET operatore_assegnato = 2
WHERE numero_pratica = 1;

-- O5: Registrazione nuova comunicazione
INSERT INTO Comunicazione (pratica, operatore, soggetto, data_contatto, tipo_contatto, esito, note_operatore)
VALUES (1, 1, 1, NOW(), 'Telefono', 'Promessa di pagamento', 'Raggiunto accordo verbale per chiusura rata entro il mese.');

-- O6: Consultazione stato pratica
SELECT 
    p.numero_pratica,
    p.stato_pratica,
    p.ammontare_dovuto,
    p.interessi_mora,
    p.debito_residuo,
    CONCAT(s.nome, ' ', s.cognome) AS cliente,
    s.cod_fiscale,
    CONCAT(o.nome, ' ', o.cognome) AS operatore_assegnato
FROM Pratica_npl p
JOIN Contratto c ON p.contratto = c.id_contratto
JOIN Soggetto s ON c.cliente_inadempiente = s.id_soggetto
JOIN Operatore o ON p.operatore_assegnato = o.id_operatore
WHERE p.numero_pratica = 1;

-- O7: Inserimento piano di rientro
INSERT INTO Piano_rientro (pratica, stato_piano, numero_rate, importo_rata, frequenza, data_accordo)
VALUES (1, 'Attivo', 12, 1000.00, 'Mensile', '2024-06-15');

-- O8: Registrazione pagamento
INSERT INTO Pagamento (pratica, piano, stato_pagamento, importo_pagato, modalita_pagamento, data_pagamento, data_ricevuta)
VALUES (1, 1, 'Incassato', 1000.00, 'Bonifico', '2024-06-20', '2024-06-21');

-- O9: Ricerca pratiche per codice fiscale
SELECT 
    s.cod_fiscale,
    CONCAT(s.nome, ' ', s.cognome) AS debitore,
    p.numero_pratica,
    p.stato_pratica,
    p.debito_residuo,
    c.numero_contratto_originario
FROM Soggetto s
JOIN Contratto c ON s.id_soggetto = c.cliente_inadempiente
JOIN Pratica_npl p ON c.id_contratto = p.contratto
WHERE s.cod_fiscale = 'RSSMRA80A01H501U';

-- O10: Statistica performance operatori
SELECT 
    id_operatore,
    nome,
    cognome,
    (SELECT COUNT(*) 
     FROM Pratica_npl 
     WHERE operatore_assegnato = Operatore.id_operatore) AS pratiche_in_carico,
    IFNULL(
        (SELECT SUM(pag.importo_pagato) 
         FROM Pagamento pag
         JOIN Pratica_npl pr ON pag.pratica = pr.numero_pratica
         WHERE pr.operatore_assegnato = Operatore.id_operatore 
           AND pag.stato_pagamento = 'Incassato'), 
    0.00) AS totale_incassato
FROM Operatore
ORDER BY totale_incassato DESC;