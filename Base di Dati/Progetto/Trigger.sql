USE Recupero_Credito_db;

DELIMITER $$

-- Trigger inerenti ai vincoli non esprimibili


-- Entità Contratto (Versione Insert)
CREATE TRIGGER controllo_contratto_data_i
BEFORE INSERT ON Contratto
FOR EACH ROW
BEGIN
	-- Verifica data
	IF NEW.data_risoluzione <= NEW.data_sottoscrizione THEN
		SIGNAL SQLSTATE '45000'
        SET MESSAGE_TEXT = 'Errore: La data di risoluzione deve essere successiva alla data di sottoscrizione';
	END IF;
END $$


-- Entità Contratto (Versione Update)
CREATE TRIGGER controllo_contratto_data_u
BEFORE UPDATE ON Contratto
FOR EACH ROW
BEGIN
	-- Verifica data
	IF NEW.data_risoluzione <= NEW.data_sottoscrizione THEN
		SIGNAL SQLSTATE '45000'
        SET MESSAGE_TEXT = 'Errore: La data di risoluzione deve essere successiva alla data di sottoscrizione';
	END IF;
END $$


-- Entità Pratica_npl
CREATE TRIGGER controllo_pratica_npl
BEFORE UPDATE ON Pratica_npl
FOR EACH ROW
BEGIN
	-- Controllo stato pratica
	IF OLD.stato_pratica IN ('Chiusa','Archiviata') AND NEW.stato_pratica != OLD.stato_pratica THEN
		SIGNAL SQLSTATE '45000'
		SET MESSAGE_TEXT = 'Errore: Impossibile modificare una pratica già Chiusa o Archiviata.';
	END IF;
    
    -- Ricalcolo  automatico del debito residuo
    IF NEW.ammontare_dovuto != OLD.ammontare_dovuto OR NEW.interessi_mora != OLD.interessi_mora THEN
	SET NEW.debito_residuo = (NEW.ammontare_dovuto + NEW.interessi_mora) - (OLD.ammontare_dovuto + OLD.interessi_mora - OLD.debito_residuo);
	END IF;
END$$


-- Entità Piano_rientro
CREATE TRIGGER controllo_piano_rientro
BEFORE INSERT ON Piano_rientro 
FOR EACH ROW
BEGIN
	DECLARE debito_attuale DECIMAL (15,2);

    -- Recupera il debito residuo della pratica
    SELECT debito_residuo INTO debito_attuale
    FROM Pratica_npl
    WHERE numero_pratica = NEW.pratica;
    -- Controlla che il totale delle rate non superi il debito
    IF (NEW.numero_rate *  NEW.importo_rata) > debito_attuale THEN
		SIGNAL SQLSTATE '45000'
        SET MESSAGE_TEXT = 'Errore: importo totale del piano supera il debito residuo della pratica.';
	END IF;
END$$

        
-- Entità Pagamento
CREATE TRIGGER controllo_pagamento
BEFORE INSERT ON Pagamento
FOR EACH ROW
BEGIN
	DECLARE debito_attuale DECIMAL(15,2);
    DECLARE data_accordo_piano DATE;
    
    SELECT debito_residuo INTO debito_attuale 
    FROM Pratica_npl
    WHERE numero_pratica = NEW.pratica;
    
    -- Controllo sull'importo del pagamento
    IF NEW.importo_pagato > debito_attuale THEN
    SIGNAL SQLSTATE '45000'
    SET MESSAGE_TEXT = 'Errore: importo pagato è superiore al debito residuo della pratica.';
    END IF;
    
    -- Controllo data del pagmento
    IF NEW.piano IS NOT NULL THEN
		SELECT data_Accordo INTO data_accordo_piano
        FROM Piano_rientro WHERE numero_piano = NEW.piano;
        
		IF NEW.data_pagamento < data_accordo_piano THEN 
			SIGNAL SQLSTATE '45000'
			SET MESSAGE_TEXT = 'Errore: La data del pagamento non può essere precedente alla data di accordo del piano di rientro.';
		END IF;
	END IF;
END$$


-- Fine Trigger inerenti ai vincoli non esprimibili
    
    
-- Anti cancellazione sui Pagamenti
CREATE TRIGGER protezione_pagamento_incassato
BEFORE DELETE ON Pagamento
FOR EACH ROW
BEGIN
	IF OLD.stato_pagamento = 'Incassato' THEN
    SIGNAL SQLSTATE '45000'
    SET MESSAGE_TEXT = 'Errore: impossibile eliminare un pagamento incassato.';
    END IF;
END$$


-- Automazione Contabile (Versione Insert)
CREATE TRIGGER scala_debito_dopo_pagamento_i
AFTER INSERT ON Pagamento
FOR EACH ROW
BEGIN
	IF NEW.stato_pagamento = 'Incassato' THEN
    UPDATE Pratica_npl
    SET debito_residuo = debito_residuo - NEW.importo_pagato
    WHERE numero_pratica = NEW.pratica;
    END IF;
END$$

-- Automazione Contabile (Versione Update)
CREATE TRIGGER scala_debito_dopo_pagamento_u
AFTER UPDATE ON Pagamento
FOR EACH ROW
BEGIN
	IF NEW.stato_pagamento = 'Incassato' AND OLD.stato_pagamento != 'Incassato' THEN
    UPDATE Pratica_npl
    SET debito_residuo = debito_residuo - NEW.importo_pagato
    WHERE numero_pratica = NEW.pratica;
    END IF;
    
    -- Pagamento era Incassato ma viene annulato
    IF OLD.stato_pagamento = 'Incassato' AND NEW.stato_pagamento != 'Incassato' THEN
    UPDATE Pratica_npl
    SET debito_residuo = debito_residuo + OLD.importo_pagato
    WHERE numero_pratica = NEW.pratica;
    END IF;
END$$

DELIMITER ;

