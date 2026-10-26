import express from 'express';
import { playService } from '../services/play.js';
import { authenticate } from '../security/middleware.js';
import { dedicatedAuthentication } from '../security/dedicated.js';

export function createPlayRouters({ service = playService, playerAuth = authenticate, serverAuth = dedicatedAuthentication() } = {}) {
  const player = express.Router(), dedicated = express.Router();
  const route = handler => async (req, res) => {
    try { res.json(await handler(req)); }
    catch (error) { res.status(error.status || 500).json({ error: error.status ? error.message : 'PLAY_OPERATION_FAILED' }); }
  };
  player.post('/:id/play', playerAuth, route(req => service.issue({ ...req.auth, characterID: req.params.id })));
  dedicated.use(serverAuth);
  dedicated.post('/admit', route(req => service.admit({ serverID: req.dedicated.serverID, ticket: req.body?.ticket })));
  dedicated.patch('/characters/:id/state', route(req => service.save({ serverID: req.dedicated.serverID, characterID: req.params.id, body: req.body })));
  return { player, dedicated };
}
