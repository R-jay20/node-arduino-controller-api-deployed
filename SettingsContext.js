import React, { createContext, useState, useEffect, useContext } from 'react';
import AsyncStorage from '@react-native-async-storage/async-storage';
import { configureApi } from '../services/apiService';

const SettingsContext = createContext();

const DEFAULT_URL = 'http://192.168.101.62:40100';
const DEFAULT_API_KEY = 'arduino_secure_20260215';

export const SettingsProvider = ({ children }) => {
  const [baseUrl, setBaseUrl] = useState(DEFAULT_URL);
  const [apiKey, setApiKey] = useState(DEFAULT_API_KEY);
  const [isLoading, setIsLoading] = useState(true);

  useEffect(() => {
    const loadSettings = async () => {
      try {
        const storedUrl = await AsyncStorage.getItem('baseUrl');
        const storedApiKey = await AsyncStorage.getItem('apiKey');

        const currentUrl = storedUrl || DEFAULT_URL;
        const currentApiKey = storedApiKey || DEFAULT_API_KEY;

        setBaseUrl(currentUrl);
        setApiKey(currentApiKey);
        // Configure the centralized API instance with loaded settings
        configureApi(currentUrl, currentApiKey);
      } catch (e) {
        console.error('Failed to load settings.', e);
      } finally {
        setIsLoading(false);
      }
    };

    loadSettings();
  }, []);

  const saveSettings = async (newUrl, newApiKey) => {
    try {
      await AsyncStorage.setItem('baseUrl', newUrl);
      await AsyncStorage.setItem('apiKey', newApiKey);
      setBaseUrl(newUrl);
      setApiKey(newApiKey);
      // Re-configure the API instance with new settings
      configureApi(newUrl, newApiKey);
    } catch (e) {
      console.error('Failed to save settings.', e);
      throw e; // Re-throw to be caught in the UI
    }
  };

  return (
    <SettingsContext.Provider
      value={{ baseUrl, apiKey, isLoading, saveSettings }}
    >
      {children}
    </SettingsContext.Provider>
  );
};

export const useSettings = () => {
  return useContext(SettingsContext);
};