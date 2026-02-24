CREATE TABLE IF NOT EXISTS sensor_logs (
    id INT AUTO_INCREMENT PRIMARY KEY,
    timestamp TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    endpoint VARCHAR(255) NOT NULL,
    method VARCHAR(10) NOT NULL,
    sensor_or_relay_id VARCHAR(255),
    payload JSON,
    status INT,
    INDEX (timestamp),
    INDEX (endpoint),
    INDEX (sensor_or_relay_id)
);
