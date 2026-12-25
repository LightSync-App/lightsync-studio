import net from 'node:net';

export const STUDIO_IPC_HEADER_SIZE = 36;
export const STUDIO_IPC_MAX_FRAME = 1024 * 1024;

export function encodeStudioFrame({ type = 0, requestId = 0n, eventSequence = 0n, flags = 0, payload = {} } = {}) {
  const json = Buffer.from(JSON.stringify(payload), 'utf8');
  if (json.length > STUDIO_IPC_MAX_FRAME) throw new RangeError('Studio IPC payload is too large');

  const frame = Buffer.alloc(STUDIO_IPC_HEADER_SIZE + json.length);
  frame.write('LSNP', 0, 'ascii');
  frame.writeUInt16LE(1, 4);
  frame.writeUInt16LE(flags, 6);
  frame.writeUInt32LE(type, 8);
  frame.writeBigUInt64LE(BigInt(requestId), 12);
  frame.writeBigUInt64LE(BigInt(eventSequence), 20);
  frame.writeUInt32LE(json.length, 28);
  frame.writeUInt32LE(0, 32);
  json.copy(frame, STUDIO_IPC_HEADER_SIZE);
  return frame;
}

export function connectStudioIpc(pipeName, { onFrame, onReady, onError, onClose } = {}) {
  if (typeof pipeName !== 'string' || !pipeName.startsWith('\\\\.\\pipe\\')) {
    throw new TypeError('A valid Windows named-pipe path is required');
  }

  const socket = net.createConnection(pipeName);
  let accumulated = Buffer.alloc(0);
  let closed = false;

  socket.on('connect', () => {
    socket.write(encodeStudioFrame({
      type: 0x0001,
      payload: { type: 'studio-hello', protocol: 1, nodeVersion: process.version },
    }));
  });

  socket.on('data', (chunk) => {
    if (closed) return;
    accumulated = accumulated.length ? Buffer.concat([accumulated, chunk]) : Buffer.from(chunk);

    while (accumulated.length >= STUDIO_IPC_HEADER_SIZE) {
      if (accumulated.subarray(0, 4).toString('ascii') !== 'LSNP') {
        closed = true;
        socket.destroy(new Error('Invalid Studio IPC magic'));
        return;
      }
      const version = accumulated.readUInt16LE(4);
      const flags = accumulated.readUInt16LE(6);
      const type = accumulated.readUInt32LE(8);
      const payloadLength = accumulated.readUInt32LE(28);
      const reserved = accumulated.readUInt32LE(32);
      if (version !== 1 || reserved !== 0 || flags !== 0) {
        closed = true;
        socket.destroy(new Error('Invalid Studio IPC header'));
        return;
      }
      if (payloadLength > STUDIO_IPC_MAX_FRAME - STUDIO_IPC_HEADER_SIZE) {
        closed = true;
        socket.destroy(new Error('Studio IPC frame is too large'));
        return;
      }
      const totalLength = STUDIO_IPC_HEADER_SIZE + payloadLength;
      if (accumulated.length < totalLength) return;

      const payloadBytes = accumulated.subarray(STUDIO_IPC_HEADER_SIZE, totalLength);
      const requestId = accumulated.readBigUInt64LE(12);
      const eventSequence = accumulated.readBigUInt64LE(20);
      accumulated = accumulated.subarray(totalLength);
      let payload;
      try {
        payload = JSON.parse(payloadBytes.toString('utf8'));
      } catch {
        closed = true;
        socket.destroy(new Error('Invalid Studio IPC JSON'));
        return;
      }
      onFrame?.({
        type,
        requestId,
        eventSequence,
        payload,
      });
    }
  });

  socket.on('ready', () => onReady?.());
  socket.on('error', (error) => onError?.(error));
  socket.on('close', () => onClose?.());

  return {
    send(framePayload) {
      if (closed || socket.destroyed) return false;
      socket.write(encodeStudioFrame(framePayload));
      return true;
    },
    close() {
      closed = true;
      socket.end();
    },
  };
}
