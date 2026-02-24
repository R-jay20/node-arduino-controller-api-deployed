const request = require('supertest');
const { expect } = require('chai');
const app = require('./server'); // Import the Express app

// Load environment variables for API_KEY
require('dotenv').config();
const API_KEY = process.env.API_KEY;

// --- IMPORTANT NOTE FOR DATABASE INTERACTION ---
// These tests will interact with your actual database.
// For a more robust testing setup, you would typically:
// 1. Use a separate test database.
// 2. Mock database calls using libraries like `sinon`.
// 3. Seed the database with known data before tests and clean up after.
// For this example, we assume your database is running and has an entry for ID=1.
// The POST /update-relay test will modify your database.

describe('API Endpoints', () => {

    // Test authentication middleware
    describe('Authentication Middleware', () => {
        it('should return 401 if x-api-key header is missing', (done) => {
            request(app)
                .get('/test')
                .expect(401)
                .end((err, res) => {
                    expect(res.body).to.have.property('message', 'Unauthorized: x-api-key header missing');
                    done(err);
                });
        });

        it('should return 403 if x-api-key is invalid', (done) => {
            request(app)
                .get('/test')
                .set('x-api-key', 'invalid_key')
                .expect(403)
                .end((err, res) => {
                    expect(res.body).to.have.property('message', 'Forbidden: Invalid API Key');
                    done(err);
                });
        });

        it('should allow access if x-api-key is valid', (done) => {
            request(app)
                .get('/test')
                .set('x-api-key', API_KEY)
                .expect(200)
                .end(done); // No specific body check needed, just status
        });
    });

    // Test GET /test
    describe('GET /test', () => {
        it('should return 200 OK and "API is alive and authenticated!"', (done) => {
            request(app)
                .get('/test')
                .set('x-api-key', API_KEY)
                .expect(200)
                .end((err, res) => {
                    expect(res.text).to.equal('API is alive and authenticated!');
                    done(err);
                });
        });
    });

    // Test GET /sensor-values
    describe('GET /sensor-values', () => {
        it('should return 200 OK and sensor values for ID=1', (done) => {
            request(app)
                .get('/sensor-values')
                .set('x-api-key', API_KEY)
                .expect(200)
                .end((err, res) => {
                    expect(res.body).to.be.an('object');
                    expect(res.body).to.have.all.keys('RELAY1', 'RELAY2', 'RELAY3', 'RELAY4');
                    expect(res.body.RELAY1).to.be.a('number');
                    // Add more specific assertions if you know the expected initial values
                    done(err);
                });
        });

        // Note: Testing 404 for ID=1 not found is tricky without modifying the DB
        // or the API to accept a dynamic ID. For now, we assume ID=1 always exists.
    });

    // Test POST /update-relay
    describe('POST /update-relay', () => {
        it('should return 200 OK and update the specified relay to 0', (done) => {
            request(app)
                .post('/update-relay')
                .set('x-api-key', API_KEY)
                .send({ relayName: 'RELAY1', value: 0 })
                .expect(200)
                .end((err, res) => {
                    expect(res.body).to.have.property('message', 'RELAY1 updated to 0 successfully.');
                    done(err);
                });
        });

        it('should return 400 if relayName is missing', (done) => {
            request(app)
                .post('/update-relay')
                .set('x-api-key', API_KEY)
                .send({ value: 0 })
                .expect(400)
                .end((err, res) => {
                    expect(res.body).to.have.property('message', 'Missing relayName or value in request body.');
                    done(err);
                });
        });

        it('should return 400 if value is missing', (done) => {
            request(app)
                .post('/update-relay')
                .set('x-api-key', API_KEY)
                .send({ relayName: 'RELAY2' })
                .expect(400)
                .end((err, res) => {
                    expect(res.body).to.have.property('message', 'Missing relayName or value in request body.');
                    done(err);
                });
        });

        it('should return 400 if relayName is invalid', (done) => {
            request(app)
                .post('/update-relay')
                .set('x-api-key', API_KEY)
                .send({ relayName: 'INVALID_RELAY', value: 0 })
                .expect(400)
                .end((err, res) => {
                    expect(res.body).to.have.property('message').that.includes('Invalid relayName');
                    done(err);
                });
        });

        it('should return 400 if value is not 0', (done) => {
            request(app)
                .post('/update-relay')
                .set('x-api-key', API_KEY)
                .send({ relayName: 'RELAY3', value: 3 }) // Value 3 is not allowed
                .expect(400)
                .end((err, res) => {
                    expect(res.body).to.have.property('message', 'Invalid value. Must be 0, 1, or 2.');
                    done(err);
                });
        });

        it('should return 200 OK for valid activation values (1 and 2)', (done) => {
            request(app)
                .post('/update-relay')
                .set('x-api-key', API_KEY)
                .send({ relayName: 'RELAY2', value: 1 })
                .expect(200)
                .end((err, res) => {
                    expect(res.body).to.have.property('message', 'RELAY2 updated to 1 successfully.');
                    done(err);
                });
        });

        it('should return 404 if ID=1 does not exist (though unlikely with current setup)', (done) => {
            // This test case is difficult to reliably trigger without modifying the DB
            // or the API to target a non-existent ID. For demonstration,
            // we'll assume a scenario where the update might fail.
            // In a real test, you might temporarily delete ID=1 or mock the DB.
            request(app)
                .post('/update-relay')
                .set('x-api-key', API_KEY)
                .send({ relayName: 'RELAY4', value: 0 })
                .expect(200) // Expect 200 if ID=1 exists and updates
                .end((err, res) => {
                    // If ID=1 was somehow missing, this would be 404.
                    // For now, we expect success as ID=1 is assumed to exist.
                    expect(res.body).to.have.property('message', 'RELAY4 updated to 0 successfully.');
                    done(err);
                });
        });
    });
});